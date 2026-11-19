# TODO

# milestone 0 (complete)
- [x] mesh
- [x] texture
- [x] shader init
- [x] primitive rendering
- [x] primitive control
    - geometry generator lambda (with params)
    - transform matrix ptr
    - position, size
    - clipping box
    - visible/enabled
- [x] classic primitives
    - [x] sliced
    - [x] icon
    - [x] text
    - [x] image
- [x] primitive ordering
    - internal counter allows you to 'reset' the order of primitives
    - i.e. every frame the counter resets
    - then subsequent calls to commitOrder() will index that primitive with the counter and increment
- [x] reorganise context
    - window
    - input
    - graphics
    - audio (FUTURE)
- [x] window operations
    - [x] icon
    - [x] cursors
    - [x] transparency
    - [x] borderless
    - [x] resizable
- [x] transparent framebuffer support (and transparent clear colour etc)
- [x] dialog windows (all errors go to these!)
    - actual minimised check
    - window heirarchy
    - top level window handles update for all children (cannot call start)
    - if the top level closes, all children do

# milestone 1 (complete)
- [x] move primitive generators out of graphics_t - they don't need to know about the graphics context at all!
- [x] input
- [x] license
- [x] line primitive
- [x] transform system
    - position, size mode
    - anchors, offset mode
    - units px, chars, percent
    - internal matrix which is calculated by the component during arrange
    - primitives get a pointer to the internal matrix

# milestone 2
- [x] clipboard read-write support
- [x] complexity debug buffer, timing and debug counters
- [x] 3D uv coordinates for 3D textures?
- [x] text support for bold in shader?
- [x] array extension for all shader modes
- [x] provide default textures (font, slice, icons)
- [x] extend slice selection to icon generator
- [x] merge atlasdesc and texture into 'atlas'

- [x] rearrange update loop so that the owner of the context handles it (rather than being an integrated loop)
- [x] framerate limiting functionality
- [x] shortcut bindings
    - global, handled by input
    - specify a trigger key + modifiers (maybe support chorded commands!)
    - can be specified with a predicate (only execute when true)
    - fires a specified callback/lambda

- [x] can we generate the atlases dynamically at runtime to save on exe size?
- [x] clean up use of weak/raw ptrs
- [ ] documentation

- [ ] widget system
    - [x] fix heirarchy system with transform (ptrs, ownership)
    - create, destroy
    - mouse up, down, click, scroll, drag, move, enter, exit
    - key down, up, repeat
    - draw
    - arrange
    - set active, visible
    - child add, remove, list
    - get desired cursor
    - [ ] documentation
    - [x] fix crash when destructing
    - [ ] context needs to handle running input checks, draw re-ordering, etc

- [ ] minor rendering issues (nine slices) when primitives are not pixel-aligned
- [x] converter from char to InputButton

# milestone 3
- [ ] README.md
- [ ] front-to-back rendering
    - primtives could be rendered in reverse order with a rasteriser config which clips all pixels already written to
    - would not work for transparency though....
    - dither option for rendering (as opposed to blending) would allow this though
- [ ] rounded line support? more advanced line support?
- [x] multiple textures in the shader for fewer rebinds/draws?
- [ ] skip rebuilding geometry where possible
    - [ ] skip primitive generate if the primitive is unmodified?
    - [ ] is it worth it to keep geometry around on the CPU? higher memory cost, lower compute cost when regenerating
    - [ ] skip primitive sort if possible
    - [ ] skip mesh upload if everything is unmodified
    - [ ] primitives are only re-ordered during the redraw function on widgets, only called when the UI tree itself changes (or when new primitives are added/removed)
        - okay but actually reordering is super cheap (i think), so maybe we just do this every time?
        - since we still need to redraw if any transforms or params have changed
        - maybe we need a flagging system with a degree of severity, should that be per-widget? per-primitive? doesn't that introduce a lot of overhead?
        - maybe keep this one in the drafts for M3 for now...
    - [x] skip mesh realloc
- [x] draw call batching
    - consecutive primitives with the same texture get combined together into one mesh
    - primitives arranged together into a single GPU buffer i think? (or maybe one per batch)
- [ ] more efficient primitive regen solution (frequently changing string, etc), avoiding lambdas
- [ ] naming cleanup/refactor (T prefix for transform, I for input, R for rendering, etc, no functions in the namespace!! maybe use sub-namespaces so that the end-user is only intended to use the topmost stuff (ideally))
- [ ] dirty flagging system for widgets/transforms/primitives
- [ ] default icon pack
- [ ] overhaul atlassing system to support unique atlas subclasses with custom uv/size calculators
- [ ] that framerate limiter sucks.
- [ ] easy transform construction
- [ ] transform transformation functions (translate, etc)
- [ ] add some assertions for stuff that should never happen (not being able to find a parent/owner/shortcut/primitive)

# milestone 4
- [ ] ui widgets
    - [ ] label
    - [ ] button
    - [ ] slider
    - [ ] textbox
    - [ ] checkbox
    - [ ] image
    - [ ] radio button
    - [ ] collapsible
    - [ ] vertical box
    - [ ] horizontal box
    - [ ] grid box
    - [ ] table
- [ ] style system
    - [ ] atlas descriptor system
    - [ ] texture bindings
    - [ ] named value queries (textures, floats, atlas entries)
    - [ ] style asset descriptor system (what did she mean by this?? atlassing and fonts i think)
    - [ ] modifiable character dimension for transform
- [ ] custom transform arrange behaviour overridden by widget
- [ ] audio
- [ ] C++ STL jettison! make it as standalone as possible
- [ ] high-performance vulkan backend
- [ ] CPU-only backend
- [ ] layoutscript mark 2!
- [ ] widget heirarchy builder tool (kind of immediate mode ish)
