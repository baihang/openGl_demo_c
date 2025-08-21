/**
 * n is 2,3,4
 * vecn: the default vector of n floats.
 * bvecn: a vector of n booleans.
 * ivecn: a vector of n integers.
 * uvecn: a vector of n unsigned integers.
 * dvecn: a vector of n double components.
 * 
 * can use (x,y,z,w) or (r,g,b,a) or (s,t,p,q)
 * 
 * layout (location = 0)：specify the input variables with location metadata so we can configure the vertex attributes on the CPU
 * 
 * uniforms: Uniforms are another way to pass data from our application on the CPU to the shaders on the GPU
 * First of all, uniforms are global. Global, meaning that a uniform variable is unique per shader program object, and can be accessed from any shader at any stage in the shader program. 
 * Second, whatever you set the uniform value to, uniforms will keep their values until they're either reset or updated.
 * 
 * 
 * in / out ：When the types and the names are equal on both sides OpenGL will link those variables together and then it is possible to send data between shaders (this is done when linking a program object)
 * 
 * Texture Wrapping：
 * GL_REPEAT: The default behavior for textures. Repeats the texture image.
 * GL_MIRRORED_REPEAT: Same as GL_REPEAT but mirrors the image with each repeat.
 * GL_CLAMP_TO_EDGE: Clamps the coordinates between 0 and 1. The result is that higher coordinates become clamped to the edge, resulting in a stretched edge pattern.
 * GL_CLAMP_TO_BORDER: Coordinates outside the range are now given a user-specified border color.
 * 
 * OpenGL should have a at least a minimum of 16 texture units for you to use which you can activate using GL_TEXTURE0 to GL_TEXTURE15. They are defined in order so we could also get GL_TEXTURE8 via GL_TEXTURE0 + 8 for example, which is useful when we'd have to loop over several texture units.
 * 
 * 1. Local coordinates are the coordinates of your object relative to its local origin; they're the coordinates your object begins in.
 * 2. The next step is to transform the local coordinates to world-space coordinates which are coordinates in respect of a larger world. These coordinates are relative to some global origin of the world, together with many other objects also placed relative to this world's origin.
 * 3. Next we transform the world coordinates to view-space coordinates in such a way that each coordinate is as seen from the camera or viewer's point of view.
 * 4. After the coordinates are in view space we want to project them to clip coordinates. Clip coordinates are processed to the -1.0 and 1.0 range and determine which vertices will end up on the screen. Projection to clip-space coordinates can add perspective if using perspective projection.
 * 5. And lastly we transform the clip coordinates to screen coordinates in a process we call viewport transform that transforms the coordinates from -1.0 and 1.0 to the coordinate range defined by glViewport. The resulting coordinates are then sent to the rasterizer to turn them into fragments.
 * 
 * Orthographic projection：defines the visible coordinates and is specified by a width, a height and a near and far plane
 * create by glm::ortho
 * 
 * Perspective projection:
 * glm::perspective 
 * first parameter defines the fov value, that stands for field of view and sets how large the viewspace is. For a realistic view it is usually set to 45 degrees,
 * The second parameter sets the aspect ratio
 * The third and fourth parameter set the near and far plane
 * 
 * 
 * Right-handed system
 * 1. Stretch your right-arm along the positive y-axis with your hand up top.
 * 2. Let your thumb point to the right.
 * 3. Let your pointing finger point up.
 * 4. Now bend your middle finger downwards 90 degrees.
 * your thumb should point towards the positive x-axis, the pointing finger towards the positive y-axis and your middle finger towards the positive z-axis.
 * 
 * 
 * camera space
 * To define a camera we need its position in world space, the direction it's looking at, a vector pointing to the right and a vector pointing upwards from the camera
 * 
 * Look At:
 * create a matrix with those 3 axes plus a translation vector and you can transform any vector to that coordinate space by multiplying it with this matrix.
 * 
 * 
 */