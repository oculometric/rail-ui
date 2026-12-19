#include "context.hpp"
#include "internal_utils.hpp"
#include "screenplay.hpp"
#include "widget.hpp"

using namespace rail;

Widget ScreenplayLoader_t::loadTreeFromBinary(const uint16_t* binary, size_t binary_length, Context context)
{
    if (binary_length < sizeof(SBinaryScreenplay))
    {
        RAIL_CHECK(true, "invalid Screenplay binary data length");
        return nullptr;
    }

    const SBinaryScreenplay* root_descriptor = reinterpret_cast<const SBinaryScreenplay*>(binary);
    if (root_descriptor->magic_version != BINARY_VERSION_1)
    {
        RAIL_CHECK(true, "invalid Screenplay binary data version");
        return nullptr;
    }
    if (root_descriptor->total_length != binary_length)
    {
        RAIL_CHECK(true, "Screenplay binary data length mismatch");
        return nullptr;
    }
    if (root_descriptor->top_level_widget_count == 0)
    {
        RAIL_CHECK(true, "Screenplay empty binary data");
        return nullptr;
    }
    if (binary[binary_length - 1] != BINARY_END_SIG)
    {
        RAIL_CHECK(true, "Screenplay invalid binary data terminator byte");
        return nullptr;
    }
    // TODO: perform hash verification

    Widget root_widget = context->createWidget<Widget>();
    root_widget->getTransform().configure(pixels(0, 0), percent(100, 100));
    Widget parent = root_widget;
    std::vector<uint16_t> parent_stack;
    parent_stack.push_back(root_descriptor->top_level_widget_count);

    size_t offset = sizeof(SBinaryScreenplay);
    while (true)
    {
        // check if we have space for the statement
        if (offset + sizeof(SBinaryStatement) > binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement truncated");
            return nullptr;
        }
        // declare the statement
        const SBinaryStatement* statement = reinterpret_cast<const SBinaryStatement*>(binary + offset);
        // check if there's enough space for the name, children, args
        offset += sizeof(SBinaryStatement);
        if (offset + statement->name_size > binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement name truncated");
            return nullptr;
        }
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) >
            binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement argument truncated");
            return nullptr;
        }
        if (offset + statement->name_size + (statement->arg_count * sizeof(SBinaryArgument)) +
                (statement->child_count * sizeof(SBinaryStatement)) >
            binary_length)
        {
            RAIL_CHECK(true, "Screenplay binary statement children truncated");
            return nullptr;
        }
        // check type hash against known type names, identify type
        if (!hasStatementTypeHash(statement->type_hash))
        {
            RAIL_CHECK(true, "Screenplay binary unknown statement type");
            return nullptr;
        }
        // TODO: check parity bits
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
        default: RAIL_CHECK(true, "Screenplay binary invalid transform layout mode"); return nullptr;
        }
        // TODO: process args
        std::vector<SConstructorArgument> arguments;
        //     TODO: check if we have space for the argument
        //     TODO: declare the argument
        //     TODO: check if there's enough space for the argument data
        //     TODO: check identifier hash against known identifiers, find arg identifier
        //     TODO: extract argument and submit to constructor

        // initialise widget and add to current parent
        Widget result = constructFromStatement(statement->type_hash, transform, arguments, context);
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
            RAIL_NEVER(true, "error while parsing Screenplay binary, possible heap corruption");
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
