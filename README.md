# PE4

**PE4** is a terrible DOS-based interactive 3D renderer written in C++ in 1995.

It renders simple polygonal 3D objects in 320x200 VGA graphics using a scanline polygon-fill approach. Objects are loaded from a text-based world file, projected into screen space, sorted roughly by depth, and drawn into a double buffer before being copied directly to VGA memory.

The renderer is primitive and occasionally draws faces in the wrong order because visibility is handled with simple painter-style sorting, not a Z-buffer.

## Features

* DOS VGA 320x200 rendering
* Borland-style BGI graphics initialization
* Direct writes to VGA memory at `0xA000`
* Double-buffered software rendering
* Filled polygon rendering using scanline bounds
* Simple perspective projection
* Object and face depth sorting
* Keyboard interrupt handler for live arrow-key navigation
* World/object data loaded from a command-line input file

## Controls

* **Up Arrow**: Move forward
* **Down Arrow**: Move backward
* **Left Arrow**: Rotate view left
* **Right Arrow**: Rotate view right
* **Esc**: Exit

## Expected Runtime Environment

This was written in Turbo C++ 3.X(?) for DOS. 

It will not compile as-is with a modern C++ compiler.

## Usage

```dos
PE4 CUBES.DAT
```

The program expects a world file path as its first command-line argument. The file describes the number of objects, each object's center point, faces, colors, and polygon vertices.

## Notes

This is not a polished engine. It is a snapshot of a learning exercise to build a software renderer: direct hardware access, hand-rolled projection, scanline polygon filling, and rough depth ordering. 


![Screenshot](3d_renderer_screenshot_PE4_CUBES_DAT.png)
