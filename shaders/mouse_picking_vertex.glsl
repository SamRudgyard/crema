#version 330                                                                        
                                                                                    
layout (location = 0) in vec3 inputPosition;                                             
                                                                                    
uniform mat4 model;                                                                  
uniform mat4 cameraMatrix;
                                                                                    
void main()                                                                         
{                                                                                   
    gl_Position = cameraMatrix * model * vec4(inputPosition, 1.0);
}
