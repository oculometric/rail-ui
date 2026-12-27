#include "context.hpp"
#include "internal_utils.hpp"
#include "screenplay.hpp"
#include "widget.hpp"

using namespace rail;

Widget ScreenplayLoader_t::loadTreeFromBinary(const uint8_t* binary, size_t binary_length)
{
    if (!binary)
    {
        RAIL_CHECK(true, "invalid Screenplay binary data pointer");
        return nullptr;
    }

    if (binary_length < sizeof(SBinaryScreenplay))
    {
        RAIL_CHECK(true, "invalid Screenplay binary data length")
        return nullptr;
    }

    const SBinaryScreenplay* root_descriptor = reinterpret_cast<const SBinaryScreenplay*>(binary);
    if (root_descriptor->magic_version != BINARY_VERSION_1)
    {
        RAIL_CHECK(true, "Screenplay binary invalid version")
        return nullptr;
    }
    if (root_descriptor->total_length != binary_length)
    {
        RAIL_CHECK(true, "Screenplay binary length mismatch")
        return nullptr;
    }
    if (root_descriptor->top_level_widget_count == 0)
    {
        RAIL_CHECK(true, "Screenplay binary empty data")
        return nullptr;
    }
    if (*reinterpret_cast<const uint16_t*>(&(binary[binary_length - 2])) != BINARY_END_SIG)
    {
        RAIL_CHECK(true, "Screenplay binary invalid terminator signature")
        return nullptr;
    }
    // perform hash verification
    size_t offset = sizeof(SBinaryScreenplay);
    if (calculateHash(binary + offset, binary_length - offset) != root_descriptor->hash)
    {
        RAIL_CHECK(true, "Screenplay binary hash check failed")
        return nullptr;
    }

    Widget root_widget = context->createWidget<Widget>();
    root_widget->getTransform().configure(pixels(0, 0), percent(100, 100));
    Widget parent = root_widget;
    std::vector<uint16_t> parent_stack;
    parent_stack.push_back(root_descriptor->top_level_widget_count);

    while (!parent_stack.empty())
    {
        // check if we have space for the statement
        if (offset + sizeof(SBinaryStatement) > binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement truncated")
            return nullptr;
        }
        // declare the statement
        const SBinaryStatement* statement = reinterpret_cast<const SBinaryStatement*>(binary + offset);
        offset += sizeof(SBinaryStatement);
        // check if there's enough space for the name, children, args
        if (offset + statement->name_size > binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement name truncated")
            return nullptr;
        }
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) >
            binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement argument truncated")
            return nullptr;
        }
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) +
                (statement->child_count * sizeof(SBinaryStatement)) >
            binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement children truncated")
            return nullptr;
        }
        // check type hash against known type names, identify type
        if (!hasStatementTypeHash(statement->type_hash))
        {
            RAIL_CHECK(true, "Screenplay binary unknown statement type")
            return nullptr;
        }
        // check parity bits
        uint16_t parity_outcome = validateParity(reinterpret_cast<const uint16_t*>(statement),
            sizeof(SBinaryStatement) / sizeof(uint16_t));
        if (parity_outcome != 0)
        {
            RAIL_CHECK(true, "Screenplay binary statement failed parity check")
            return nullptr;
        }
        // extract name
        const char* name = reinterpret_cast<const char*>(binary + offset);
        offset += statement->name_size;
        // extract transform
        const TVec2 coord_a = TVec2({ statement->coordinates[0], statement->units[0] },
            { statement->coordinates[1], statement->units[1] });
        const TVec2 coord_b = TVec2({ statement->coordinates[2], statement->units[2] },
            { statement->coordinates[3], statement->units[3] });
        Transform transform;
        switch (statement->transform_mode)
        {
        case LAYOUT_POSITION_SIZE:
            transform = Transform::make(coord_a, coord_b, statement->anchors[0], statement->anchors[1]);
            break;
        case LAYOUT_ANCHOR_OFFSET:
            transform = Transform::make(statement->anchors[0], coord_a, statement->anchors[1], coord_b);
            break;
        default: RAIL_CHECK(true, "Screenplay binary invalid transform layout mode") return nullptr;
        }
        // process arguments
        std::vector<SConstructorArgument> arguments;
        for (uint8_t arg_index = 0; arg_index < statement->arg_count; ++arg_index)
        {
            // check if we have space for the argument
            if (offset + sizeof(SBinaryArgument) > binary_length)
            {
                RAIL_CHECK(true, "Screenplay binary argument truncated")
                return nullptr;
            }
            // declare the argument
            const SBinaryArgument* argument = reinterpret_cast<const SBinaryArgument*>(binary + offset);
            offset += sizeof(SBinaryArgument);
            // check if there's enough space for the argument data
            size_t arg_data_size = 0;
            switch (argument->type_id)
            {
            case ARGUMENT_TYPE_INTEGER: arg_data_size = sizeof(int); break;
            case ARGUMENT_TYPE_IVEC2:   arg_data_size = sizeof(IVec2); break;
            case ARGUMENT_TYPE_IVEC3:   arg_data_size = sizeof(IVec3); break;
            case ARGUMENT_TYPE_IVEC4:   arg_data_size = sizeof(IVec4); break;
            case ARGUMENT_TYPE_FLOAT:   arg_data_size = sizeof(float); break;
            case ARGUMENT_TYPE_FVEC2:   arg_data_size = sizeof(FVec2); break;
            case ARGUMENT_TYPE_FVEC3:   arg_data_size = sizeof(FVec3); break;
            case ARGUMENT_TYPE_FVEC4:   arg_data_size = sizeof(FVec4); break;
            case ARGUMENT_TYPE_STRING:  arg_data_size = sizeof(uint16_t); break;
            default: RAIL_CHECK(true, "Screenplay binary invalid argument type") return nullptr;
            }
            // check identifier hash against known identifiers, find arg identifier
            if (offset + arg_data_size > binary_length)
            {
                RAIL_CHECK(true, "Screenplay binary argument truncated")
                return nullptr;
            }
            // verify the argument name hash is valid
            if (!hasArgumentIdentifierHash(statement->type_hash, argument->identifier_hash))
            {
                RAIL_CHECK(true, "Screenplay binary unknown argument identifier")
                return nullptr;
            }
            // extract argument and submit to constructor
            switch (argument->type_id)
            {
            case ARGUMENT_TYPE_INTEGER:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const int*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC2:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const IVec2*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC3:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const IVec3*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC4:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const IVec4*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FLOAT:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const float*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC2:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const FVec2*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC3:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const FVec3*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC4:
                arguments.emplace_back(argument->type_id, *reinterpret_cast<const FVec4*>(binary + offset));
                break;
            case ARGUMENT_TYPE_STRING:
                offset += arg_data_size;
                arg_data_size = *reinterpret_cast<const uint16_t*>(binary + offset);
                if (offset + arg_data_size > binary_length)
                {
                    RAIL_CHECK(true, "Screenplay binary argument truncated")
                    return nullptr;
                }
                arguments.emplace_back(argument->type_id, reinterpret_cast<const char*>(binary + offset),
                    arg_data_size);
                break;
            default: RAIL_CHECK(true, "Screenplay binary invalid argument type") return nullptr;
            }
            offset += arg_data_size;
        }

        // initialise widget and add to current parent
        Widget result = constructFromStatement(statement->type_hash, transform, arguments);
        if (statement->name_size > 0) result->setName(name, statement->name_size);
        result->setParent(parent);

        // process children
        if (statement->child_count > 0)
        {
            // if child count is greater than zero, set parent and push child count, return to top
            parent = result;
            parent_stack.push_back(statement->child_count);
            continue;
        }
        else if (parent_stack.empty())
        {
            RAIL_NEVER(true, "error while parsing Screenplay binary, possible stack corruption")
            return nullptr;
        }

        while (--parent_stack.back() == 0)
        {
            // we've finished traversing the current sequence of children, so step up to the parent
            // and pop the stack
            parent = parent->getParent();
            parent_stack.pop_back();
            if (parent_stack.empty())
            {
                // we've reached the end of the list of widgets, so we're done.
                break;
            }
            // we decrement the parent's counter as well, since we've finished parsing the child
        }

        // otherwise we return to top
        continue;
    }

    return root_widget;
}
