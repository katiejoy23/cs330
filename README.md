# CS 330: Computational Graphics and Visualization – Final Project

**Author:** Katie Moore

## Repository Contents

- **3D Scene ZIP folder:** the Visual Studio project for my OpenGL kitchen counter scene, including the source code, shaders, textures, and the executable.
- **Design Decisions document:** a short write-up of the choices I made while building the scene.

The scene shows a kitchen counter with a cutting board, an apple, a ceramic mug, an olive oil bottle, and a salt shaker on a wooden table. Every object is built from basic shapes (planes, boxes, spheres, cylinders, tapered cylinders, and a torus). The scene uses textures, materials, and two colored lights. You can move the camera with the keyboard and mouse, and switch between perspective and orthographic views.

## 1. How do I approach designing software?

This project taught me to design from a plan before writing code. My Milestone One proposal broke each real object into basic shapes, and that plan became my blueprint. For example, I knew the mug was a cylinder with a torus handle and the bottle was several stacked cylinders before I opened Visual Studio. My process was to plan the scene, build one object at a time, add textures, add lighting, and then add camera controls. Each stage built on the one before it, so I could check my work as I went.

I also learned to design for reuse. I gave each object its own function, such as a function for the mug and one for the bottle. That made the scene easier to read, fix, and change. I can use the same approach in future work: break a big problem into small pieces, plan each piece, and keep the code organized so it is easy to come back to.

## 2. How do I approach developing programs?

I learned several new strategies on this project. I used helper functions for repeated work like placing shapes and setting materials, and I used comments and consistent formatting so my code was easy to follow. I also learned to test small changes before moving on. When something went wrong, like a texture not loading or the camera jumping, I fixed one problem at a time instead of changing everything at once.

Iteration was a big part of my development. Each milestone added something new: first the basic shapes, then the camera, then textures, then lighting. I also revised earlier work after instructor feedback, including rebuilding my milestones around objects from my approved proposal. That taught me to reread the requirements and my own plan before building. By the final project, I was working in a more careful and organized way: I planned first, built in stages, tested often, and checked my work against the rubric.

## 3. How can computer science help me in reaching my goals?

Computational graphics gave me skills I can use in my education. I now understand how 3D objects are positioned, how textures and lighting work, and how a camera shows a scene. Those ideas connect to later courses in areas like game engines, simulation, and data visualization, and they build my confidence in math and problem solving.

For my career, I want to work in game development. The skills from this course, including transformations, textures, materials, lighting, and camera control, are the same core ideas that game engines use. This project is also a portfolio piece that shows I can plan, build, and explain a 3D scene. In the future, I want to learn more advanced topics like shadows, shaders, and loading detailed models so I can start building my own small games.
