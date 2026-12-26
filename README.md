# quake2pp
Quake 2, in C++ (mostly), with global illumination and more BS that will come to my mind in future

## What is this exactly?
So, I thought once <i>How hard would it be to make 3 lighting techniques that shouldn't work in real time work in real time?</i>. That's where idea of implemeting:
- Radiosity,
- Photon Mapping and
- Path tracing

came to my mind. That's it.<br>
Quake 2 was perfect for the test case as it isn't demanding

##### Also why C++ and not C?
I wanted to use C, but C++ was easier to reason about and read through. That's it.<br>

## Quake 2 files
All Quake 2 source files used by this project are inside [src/quake2/](src/quake2/) folder. They are in unchanged form from original.<br>
Files based on Quake 2 source code will be marked inside them at first line of code

## Why?
I find bending silicon to my will amusing

## What hardware do I have to prove it work, you might ask?
... GTX 1050. CPU and RAM wouldn't die here.


## Scope of that project
Combined radiosity, photon mapping and path tracing used to solve lighting in Quake 2 with calculating everything each frame. There are no baked or precalculated light data.
There also no saved data from past frames. Everything is reconstructed in real time.

## Target
60 FPS. There may be some tricks here and there to acheive that, while everything still remains `per frame`

## Currently available
- Vulkan wrapper for convinience

## License
Original Quake 2 source code GNU GPL v2 [license](LICENSE)
