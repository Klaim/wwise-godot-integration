#include "ak_environment.h"

#include <cassert>
#include <string>
#include <vector>

void AkEnvironment::_bind_methods()
{
	ClassDB::bind_method(D_METHOD("_on_area_entered", "area"), &AkEnvironment::_on_area_entered);
	ClassDB::bind_method(D_METHOD("_on_area_exited", "area"), &AkEnvironment::_on_area_exited);
	ClassDB::bind_method(D_METHOD("set_aux_bus", "aux_bus"), &AkEnvironment::set_aux_bus);
	ClassDB::bind_method(D_METHOD("get_aux_bus"), &AkEnvironment::get_aux_bus);
	ClassDB::bind_method(D_METHOD("set_priority", "priority"), &AkEnvironment::set_priority);
	ClassDB::bind_method(D_METHOD("get_priority"), &AkEnvironment::get_priority);

	ADD_PROPERTY(
			PropertyInfo(Variant::OBJECT, "aux_bus", PROPERTY_HINT_NONE, "WwiseAuxBus"), "set_aux_bus", "get_aux_bus");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "priority", PROPERTY_HINT_NONE), "set_priority", "get_priority");
}

void AkEnvironment::_enter_tree()
{
	RETURN_IF_EDITOR;

	connect("area_entered", callable_mp(this, &AkEnvironment::_on_area_entered));
	connect("area_exited", callable_mp(this, &AkEnvironment::_on_area_exited));

	connect("body_entered", callable_mp(this, &AkEnvironment::_on_body_entered));
	connect("body_exited", callable_mp(this, &AkEnvironment::_on_body_exited));
}

void AkEnvironment::_exit_tree()
{
	RETURN_IF_EDITOR;

	disconnect("area_entered", callable_mp(this, &AkEnvironment::_on_area_entered));
	disconnect("area_exited", callable_mp(this, &AkEnvironment::_on_area_exited));

	disconnect("body_entered", callable_mp(this, &AkEnvironment::_on_body_entered));
	disconnect("body_exited", callable_mp(this, &AkEnvironment::_on_body_exited));
}

namespace {
	auto apply_if_event3d(Node* maybe_event, std::invocable<AkEvent3D&> auto operation) -> bool
	{
		if (maybe_event->get_class() == "AkEvent3D")
		{
			AkEvent3D* event = Object::cast_to<AkEvent3D>(maybe_event);
			if (event)
			{
				if (event->get_is_environment_aware())
				{
					operation(*event);
					return true;
				}
			}
		}

		return false;
	}

	auto add_environment_if_event(AkEnvironment& env, Node* maybe_event) -> bool
	{
		return apply_if_event3d(maybe_event, [&](AkEvent3D& event){
			event.environment_data->add_environment(&env);
			UtilityFunctions::print("ADDED ENV TO ", child->get_name());
		});
	}

	auto remove_environment_if_event(AkEnvironment& env, Node* maybe_event) -> bool
	{
		return apply_if_event3d(maybe_event, [&](AkEvent3D& event){
			event.environment_data->remove_environment(&env);
			UtilityFunctions::print("REMOVED ENV FROM ", child->get_name());
		});
	}

}

void AkEnvironment::_on_area_entered(const Area3D* area)
{
	Node* parent = area->get_parent();

	if (parent)
	{
		add_environment_if_event(*this, parent);
	}
}

void AkEnvironment::_on_area_exited(const Area3D* area)
{
	Node* parent = area->get_parent();

	if (parent)
	{
		remove_environment_if_event(*this, parent);
	}
}

namespace {
	auto all_children_of_type(const Node& parent, const char* class_name) -> std::vector<Node*>
	{
		std::vector<Node*> result;
		godot::Array children = parent.get_children();
		for(auto idx = 0; idx < children.size(); ++idx)
		{
			Node* child = Object::cast_to<Node>(children[idx]);
			assert(child);
			if(child->get_class() == godot::String(class_name))
			{
				result.push_back(child);
			}
			result.append_range(all_children_of_type(*child, class_name));
		}

		return result;
	}

}

void AkEnvironment::_on_body_entered(const Node3D* body)
{
	UtilityFunctions::print("ENTERED ENV ", get_name(), " : ", body->get_name());

	auto children = all_children_of_type(*body, "AkEvent3D");
	for(Node* child : children)
	{
		add_environment_if_event(*this, child);
	}
}

void AkEnvironment::_on_body_exited(const Node3D* body)
{
	UtilityFunctions::print("EXITED ENV ", get_name(), " : ", body->get_name());

	auto children = all_children_of_type(*body, "AkEvent3D");
	for(Node* child : children)
	{
		remove_environment_if_event(*this, child);
	}
}


void AkEnvironment::set_aux_bus(const Ref<WwiseAuxBus>& aux_bus)
{
	this->aux_bus = aux_bus;
	notify_property_list_changed();
}

Ref<WwiseAuxBus> AkEnvironment::get_aux_bus() const { return aux_bus; }

void AkEnvironment::set_priority(int priority) { this->priority = priority; }

int AkEnvironment::get_priority() const { return priority; }