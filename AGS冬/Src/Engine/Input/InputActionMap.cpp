#include "Engine/Input/InputActionMap.h"

#include <nlohmann/json.hpp>
#include "Engine/Core/Input.h"

InputActionMap::InputActionMap(const std::string& name)
	: name_(name)
{
}

void InputActionMap::AddAction(const std::string& name, const std::string& displayName, int defaultKey, int defaultPadButton)
{
	Action action;
	action.name = name;
	action.displayName = displayName;
	action.defaults = { defaultKey, defaultPadButton };
	action.bindings = action.defaults;
	actions_.push_back(action);
}

bool InputActionMap::IsPressed(const std::string& name) const
{
	const Action* action = Find(name);
	if (!isEnabled_ || action == nullptr)
	{
		return false;
	}
	const int key = action->bindings[static_cast<size_t>(INPUT_DEVICE::KEYBOARD)];
	const int button = action->bindings[static_cast<size_t>(INPUT_DEVICE::GAMEPAD)];
	return (key != UNBOUND_INPUT && Input::GetKey(key)) || (button != UNBOUND_INPUT && Input::GetPadButton(button));
}

bool InputActionMap::WasPressed(const std::string& name) const
{
	const Action* action = Find(name);
	if (!isEnabled_ || action == nullptr)
	{
		return false;
	}
	const int key = action->bindings[static_cast<size_t>(INPUT_DEVICE::KEYBOARD)];
	const int button = action->bindings[static_cast<size_t>(INPUT_DEVICE::GAMEPAD)];
	return (key != UNBOUND_INPUT && Input::GetKeyDown(key)) || (button != UNBOUND_INPUT && Input::GetPadButtonDown(button));
}

int InputActionMap::GetBinding(const std::string& name, INPUT_DEVICE device) const
{
	const Action* action = Find(name);
	return action != nullptr ? action->bindings[static_cast<size_t>(device)] : UNBOUND_INPUT;
}

void InputActionMap::SetBinding(const std::string& name, INPUT_DEVICE device, int code)
{
	Action* action = Find(name);
	if (action == nullptr)
	{
		return;
	}
	const size_t slot = static_cast<size_t>(device);
	// 同じキーを使っている操作があれば、こちらの元のキーと入れ替える
	for (Action& other : actions_)
	{
		if (&other != action && code != UNBOUND_INPUT && other.bindings[slot] == code)
		{
			other.bindings[slot] = action->bindings[slot];
		}
	}
	action->bindings[slot] = code;
	++version_;
}

void InputActionMap::ResetToDefault()
{
	for (Action& action : actions_)
	{
		action.bindings = action.defaults;
	}
	++version_;
}

const std::vector<InputActionMap::Action>& InputActionMap::GetActions() const
{
	return actions_;
}

void InputActionMap::SetEnabled(bool isEnabled)
{
	isEnabled_ = isEnabled;
}

bool InputActionMap::IsEnabled() const
{
	return isEnabled_;
}

int InputActionMap::GetVersion() const
{
	return version_;
}

void InputActionMap::ToJson(nlohmann::json& json) const
{
	// { "Jump": { "keyboard": 57, "gamepad": 12 }, ... }
	json = nlohmann::json::object();
	for (const Action& action : actions_)
	{
		nlohmann::json& entry = json[action.name];
		for (size_t device = 0; device < action.bindings.size(); ++device)
		{
			entry[InputBinding::GetDeviceName(static_cast<INPUT_DEVICE>(device))] = action.bindings[device];
		}
	}
}

void InputActionMap::FromJson(const nlohmann::json& json)
{
	if (!json.is_object())
	{
		return;
	}
	for (Action& action : actions_)
	{
		const auto entry = json.find(action.name);
		if (entry == json.end() || !entry->is_object())
		{
			continue;
		}
		for (size_t device = 0; device < action.bindings.size(); ++device)
		{
			const auto value = entry->find(InputBinding::GetDeviceName(static_cast<INPUT_DEVICE>(device)));
			if (value != entry->end() && value->is_number_integer())
			{
				action.bindings[device] = value->get<int>();
			}
		}
	}
	++version_;
}

const InputActionMap::Action* InputActionMap::Find(const std::string& name) const
{
	for (const Action& action : actions_)
	{
		if (action.name == name)
		{
			return &action;
		}
	}
	return nullptr;
}

InputActionMap::Action* InputActionMap::Find(const std::string& name)
{
	for (Action& action : actions_)
	{
		if (action.name == name)
		{
			return &action;
		}
	}
	return nullptr;
}
