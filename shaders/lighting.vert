#version 430 core
// prepare each model corner for drawing: put it in the right place on screen and pass its surface and texture information to lighting.frag which calculates the colors.

// 3 lines tell the vertex shader where to read each corner’s data from
layout (location = 0) in vec3 aPos; //where the corner is.(position)
layout (location = 1) in vec3 aNormal; //which way its surface faces.(surface direction)
layout (location = 2) in vec2 aTexCoords; //which part of the image goes there(texture location)

//send information from lighting.vert to lighting.frag for each corner
out vec3 FragPos; //the corner’s position in the room, used for lighting.
out vec3 localPos; //its original position inside the model
out vec3 Normal; //used to work out how light hits it.
out vec2 TexCoords;

//uniform means C++ supplies this value to the shader before drawing and mat4 is a 4×4 matrix that is a bundle of numbers used to transform positions.
uniform mat4 model;//Places this object in the room—its position, rotation, and size.
uniform mat4 view; //Sets the view from the camera's position and direction.
uniform mat4 projection; //Shapes the camera view for the screen, such as perspective or a fixed view.


void main() //runs once for each model vertex and prepares data for the fragment shader and tells OpenGL where to draw it.
{
    //carry information onward to lighting.frag.
    FragPos = vec3(model * vec4(aPos, 1.0)); //Take the corner's original position, aPos, and use model to move it to its position in the room. Save that room position in FragPos.
    localPos = aPos;
    Normal = mat3(transpose(inverse(model))) * aNormal; //Adjust the surface direction, aNormal to match the object's transform. This matters if the object is stretched.
    TexCoords = aTexCoords;//provide texture to corner

    //gives OpenGL the corner's final position for the camera view.
    gl_Position = projection * view * vec4(FragPos, 1.0); //Use the camera view and projection to calculate where this corner appears on screen
}
