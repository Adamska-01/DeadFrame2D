#pragma once
#include "Models/Input/ActionMap/InputActionMap.h"
#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>


namespace DF2D::Models
{
	struct InputActionMapBucket
	{
		std::vector<InputActionMap> actionMaps;


		/**
		 * @brief Layers another bucket on top of this one, so an application can add to the engine's default
		 *        actions or change them without copying them.
		 *
		 * Matching is by name, and an existing item keeps its place:
		 * - a map that does not exist yet is added; one that does is merged into;
		 * - an action that does not exist yet is added; one that does is replaced (its processors can change,
		 *   its value type cannot, since the bindings written for it depend on that);
		 * - a binding that does not exist yet is added; one that does is replaced.
		 *
		 * Nothing is removed, so the engine's other bindings of a replaced action stay.
		 *
		 * @throws std::runtime_error If the other bucket repeats a name within itself (that is a mistake, not an
		 *         override), or replaces an action with one of a different value type. Nothing is merged then.
		 */
		void Merge(const InputActionMapBucket& other)
		{
			auto problems = std::vector<std::string>();

			CollectDuplicateNames(other, problems);

			for (const auto& map : other.actionMaps)
			{
				const auto* existingMap = FindMap(map.name);

				if (existingMap == nullptr)
					continue;

				for (const auto& action : map.actions)
				{
					const auto* existing = FindByName(existingMap->actions, action.name);

					if (existing != nullptr && existing->valueType != action.valueType)
						problems.push_back("Action '" + map.name + "/" + action.name + "' cannot be replaced with a different value type");
				}
			}

			ThrowIfAny(problems, "Input action maps cannot be merged");

			for (const auto& map : other.actionMaps)
			{
				auto* target = FindMap(map.name);

				if (target == nullptr)
				{
					actionMaps.push_back(map);
					continue;
				}

				for (const auto& action : map.actions)
				{
					ReplaceOrAdd(target->actions, action);
				}

				for (const auto& binding : map.bindings)
				{
					ReplaceOrAdd(target->bindings, binding);
				}
			}
		}


		/**
		 * @brief Checks that the action maps hang together, so a mistake in a config file fails at startup with
		 *        a message naming it, instead of an action that quietly never fires.
		 *
		 * - names are unique: maps, and actions and bindings within a map;
		 * - every binding names an action of its map;
		 * - every action has at least one binding;
		 * - every binding produces a value its action can hold (a "Simple" binding gives a bool or float, a
		 *   "Composite1D" a float, "Composite2D" and "Axis2D" a Vector2; an action of type "Any" takes all).
		 *
		 * @throws std::runtime_error Listing every problem found, not only the first.
		 */
		void Validate() const
		{
			auto problems = std::vector<std::string>();

			CollectDuplicateNames(*this, problems);

			for (const auto& map : actionMaps)
			{
				for (const auto& binding : map.bindings)
				{
					const auto* action = FindByName(map.actions, binding.action);

					if (action == nullptr)
					{
						problems.push_back("Binding '" + map.name + "/" + binding.name + "' names the action '" + binding.action + "', which the map does not have");
						continue;
					}

					if (!CanHold(action->valueType, binding.input.bindingType))
						problems.push_back("Binding '" + map.name + "/" + binding.name + "' gives a value that action '" + action->name + "' cannot hold");
				}

				for (const auto& action : map.actions)
				{
					auto isBound = std::any_of(
						map.bindings.begin(),
						map.bindings.end(),
						[&action](const Binding& binding) { return binding.action == action.name; });

					if (!isBound)
						problems.push_back("Action '" + map.name + "/" + action.name + "' has no bindings");
				}
			}

			ThrowIfAny(problems, "Input action maps are not valid");
		}


		NLOHMANN_DEFINE_TYPE_INTRUSIVE(InputActionMapBucket, actionMaps)


	private:
		static bool CanHold(ValueType valueType, BindingType bindingType)
		{
			if (valueType == ValueType::ANY)
				return true;

			switch (bindingType)
			{
			case BindingType::SIMPLE:
				return valueType == ValueType::BOOL || valueType == ValueType::FLOAT;

			case BindingType::COMPOSITE_1D:
				return valueType == ValueType::FLOAT;

			case BindingType::COMPOSITE_2D:
			case BindingType::AXIS_2D:
				return valueType == ValueType::VECTOR2;
			}

			return false;
		}

		template<typename T>
		static const T* FindByName(const std::vector<T>& items, const std::string& name)
		{
			auto it = std::find_if(items.begin(), items.end(), [&name](const T& item) { return item.name == name; });

			return it == items.end() ? nullptr : &*it;
		}

		template<typename T>
		static void ReplaceOrAdd(std::vector<T>& items, const T& item)
		{
			auto it = std::find_if(items.begin(), items.end(), [&item](const T& existing) { return existing.name == item.name; });

			if (it == items.end())
				items.push_back(item);
			else
				*it = item;
		}

		InputActionMap* FindMap(const std::string& name)
		{
			auto it = std::find_if(actionMaps.begin(), actionMaps.end(), [&name](const InputActionMap& map) { return map.name == name; });

			return it == actionMaps.end() ? nullptr : &*it;
		}

		template<typename T>
		static void CollectDuplicates(const std::vector<T>& items, const std::string& what, const std::string& scope, std::vector<std::string>& problems)
		{
			auto seen = std::unordered_set<std::string>();

			for (const auto& item : items)
			{
				if (!seen.insert(item.name).second)
					problems.push_back(what + " '" + scope + item.name + "' is defined more than once");
			}
		}

		static void CollectDuplicateNames(const InputActionMapBucket& bucket, std::vector<std::string>& problems)
		{
			CollectDuplicates(bucket.actionMaps, "Action map", "", problems);

			for (const auto& map : bucket.actionMaps)
			{
				CollectDuplicates(map.actions, "Action", map.name + "/", problems);
				CollectDuplicates(map.bindings, "Binding", map.name + "/", problems);
			}
		}

		static void ThrowIfAny(const std::vector<std::string>& problems, const std::string& summary)
		{
			if (problems.empty())
				return;

			auto message = summary + ":";

			for (const auto& problem : problems)
			{
				message += "\n - " + problem;
			}

			throw std::runtime_error(message);
		}
	};
}