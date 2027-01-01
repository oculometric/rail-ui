#include "context.hpp"
#include "internal_utils.hpp"
#include "screenplay.hpp"
#include "widget.hpp"

using namespace rail;

#if RAIL_ENABLE_SCREENPLAY

#define PARSE_ERROR(desc)                               \
    {                                                   \
        printf("Screenplay parsing error: " desc "\n"); \
        /*__debugbreak();*/                             \
        return nullptr;                                 \
    }
#define BINARY_ERROR(desc)                                      \
    {                                                           \
        printf("Screenplay binary encoding error: " desc "\n"); \
        /*__debugbreak();*/                                     \
        return nullptr;                                         \
    }

#endif

Widget ScreenplayLoader_t::loadTreeFromBinary(const uint8_t* binary, size_t binary_length)
{
#if RAIL_ENABLE_SCREENPLAY
    if (!binary) BINARY_ERROR("invalid data pointer")

    if (binary_length < sizeof(SBinaryScreenplay)) BINARY_ERROR("invalid data length")

    const SBinaryScreenplay* root_descriptor = reinterpret_cast<const SBinaryScreenplay*>(binary);
    if (root_descriptor->magic_version != BINARY_VERSION_1) BINARY_ERROR("invalid version/magic")
    if (root_descriptor->total_length != binary_length) BINARY_ERROR("header length mismatch")
    if (root_descriptor->top_level_widget_count == 0) PARSE_ERROR("file contains no widgets")
    if (*reinterpret_cast<const uint16_t*>(&(binary[binary_length - 2])) != BINARY_END_SIG)
        BINARY_ERROR("invalid terminator signature")
    // perform hash verification
    size_t offset = sizeof(SBinaryScreenplay);
    if (calculateHash(binary + offset, binary_length - offset) != root_descriptor->hash)
        BINARY_ERROR("header hash check failed")

    Widget root_widget = context->createWidget<Widget>();
    root_widget->getTransform().configure(pixels(0, 0), percent(100, 100));
    Widget parent = root_widget;
    std::vector<uint16_t> parent_stack;
    parent_stack.push_back(root_descriptor->top_level_widget_count);

    while (!parent_stack.empty())
    {
        // check if we have space for the statement
        if (offset + sizeof(SBinaryStatement) > binary_length) BINARY_ERROR("statement truncated")
        // declare the statement
        const SBinaryStatement* statement = reinterpret_cast<const SBinaryStatement*>(binary + offset);
        offset += sizeof(SBinaryStatement);
        // check if there's enough space for the name, children, args
        if (offset + statement->name_size > binary_length) BINARY_ERROR("statement name truncated")
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) >
            binary_length)
            BINARY_ERROR("statement argument truncated")
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) +
                (statement->child_count * sizeof(SBinaryStatement)) >
            binary_length)
            BINARY_ERROR("statement children truncated")
        // check type hash against known type names, identify type
        if (!hasStatementTypeHash(statement->type_hash)) PARSE_ERROR("unknown statement type name")
        // check parity bits
        uint16_t parity_outcome = validateParity(reinterpret_cast<const uint16_t*>(statement),
            sizeof(SBinaryStatement) / sizeof(uint16_t));
        if (parity_outcome != 0) BINARY_ERROR("statement parity check failed")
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
        default: PARSE_ERROR("invalid transform layout mode")
        }
        // process arguments
        std::vector<SConstructorArgument> arguments;
        for (uint8_t arg_index = 0; arg_index < statement->arg_count; ++arg_index)
        {
            // check if we have space for the argument
            if (offset + sizeof(SBinaryArgument) > binary_length) BINARY_ERROR("argument truncated")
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
            default:                    PARSE_ERROR("invalid argument type")
            }
            // check identifier hash against known identifiers, find arg identifier
            if (offset + arg_data_size > binary_length) BINARY_ERROR("argument truncated")
            // verify the argument name hash is valid
            if (!hasArgumentIdentifierHash(statement->type_hash, argument->identifier_hash))
                PARSE_ERROR("unknown argument identifier")
            // extract argument and submit to constructor
            switch (argument->type_id)
            {
            case ARGUMENT_TYPE_INTEGER:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const int*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC2:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const IVec2*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC3:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const IVec3*>(binary + offset));
                break;
            case ARGUMENT_TYPE_IVEC4:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const IVec4*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FLOAT:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const float*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC2:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const FVec2*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC3:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const FVec3*>(binary + offset));
                break;
            case ARGUMENT_TYPE_FVEC4:
                arguments.emplace_back(argument->identifier_hash,
                    *reinterpret_cast<const FVec4*>(binary + offset));
                break;
            case ARGUMENT_TYPE_STRING:
                arg_data_size = *reinterpret_cast<const uint16_t*>(binary + offset);
                offset += sizeof(uint16_t);
                if (offset + arg_data_size > binary_length) BINARY_ERROR("argument truncated")
                arguments.emplace_back(argument->identifier_hash,
                    reinterpret_cast<const char*>(binary + offset), arg_data_size);
                break;
            default: PARSE_ERROR("invalid argument type")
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
#else
    return nullptr;
#endif
}
