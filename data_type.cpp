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
 */