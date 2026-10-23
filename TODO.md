# TODO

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
- [ ] classic primitives
    - [x] sliced
    - [x] icon
    - [x] text
    - [x] image
    - [ ] line
- [x] primitive ordering
    - internal counter allows you to 'reset' the order of primitives
    - i.e. every frame the counter resets
    - then subsequent calls to commitOrder() will index that primitive with the counter and increment
- [ ] primitives are only re-ordered during the redraw function on components, only called when the UI tree itself changes (or when new primitives are added/removed)
- [ ] draw call batching
    - consecutive primitives with the same texture get combined together into one mesh
    - primitives arranged together into a single GPU buffer i think? (or maybe one per batch)
- [ ] front-to-back rendering
    - primtives could be rendered in reverse order with a rasteriser config which clips all pixels already written to
    - would not work for transparency though....
    - dither option for rendering (as opposed to blending) would allow this though
- [ ] window operations
    - icon
    - cursors
- [ ] input
- [ ] text support for bold in shader?
- [ ] multiple textures in the shader for fewer rebinds/draws?
- [ ] style system
- [ ] component system
    - create, destroy
    - mouse up, down, click, scroll, drag, move, enter, exit
    - key down, up, repeat
    - draw
    - arrange
    - set active, visible
    - child add, remove, list
- [ ] transform system
    - position, size mode
    - anchors, offset mode
    - units px, chars, percent
    - internal matrix which is calculated by the component during arrange
    - primitives get a pointer to the internal matrix
- [ ] documentation
- [ ] skip rebuilding geometry where possible (skip primitive generate if we can, skip mesh upload, skip mesh realloc)



context
| graphics
| audio
| input