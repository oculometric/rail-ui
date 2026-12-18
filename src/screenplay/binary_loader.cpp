#include "internal_utils.hpp"
#include "screenplay.hpp"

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
    if (binary[binary_length - 1] != BINARY_END_SIG)
    {
        RAIL_CHECK(true, "Screenplay invalid binary data terminator byte");
        return nullptr;
    }
    // TODO: perform hash verification

    const uint16_t* target = binary + sizeof(SBinaryScreenplay);
    // TODO: check if we have space for the statement
    // TODO: declare the statement
    // TODO: check if there's enough space for the name, children, args
    // TODO: check type hash against known type names, identify type
    // TODO: check parity bits
    // TODO: extract name
    // TODO: extract transform
    // TODO: process args
    //     TODO: check if we have space for the argument
    //     TODO: declare the argument
    //     TODO: check if there's enough space for the argument data
    //     TODO: check identifier hash against known identifiers, find arg identifier
    //     TODO: extract argument and submit to constructor
    // TODO: initialise widget and add to current parent
    // TODO: === FIGURE OUT WAY TO LOOP OVER CHILDREN WITHOUT A STACK AND WITHOUT NESTING

    // TODO: if child count is greater than zero, set parent and push child count, return to top
    // TODO: if parent child count is 
    //     TODO: pop parent and child count, then repeat this step TODO NO THIS WILL NOT WORK CORRECTLY. NEED TO CHECK
    //     TODO: otherwise decrement child count and return to top
    
    

    // TODO: binary to widget tree, with error checks (overall size, overall hash, statement parity bits)

    return nullptr;
}
