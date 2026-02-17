#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>

// Window dimensions
const GLuint WIDTH = 1200, HEIGHT = 900;

// Camera
glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);
float yaw   = -90.0f;	
float pitch =  0.0f;
float lastX =  WIDTH / 2.0;
float lastY =  HEIGHT / 2.0;
float fov   =  45.0f;
bool firstMouse = true;
float deltaTime = 0.0f;	
float lastFrame = 0.0f;

// Quantum numbers for Hydrogen (initial state) -> TODO: make this modular so we can add more atoms / molecules
int n = 1; // Quantum principle number -> energy of electron shell
int l = 0; // Angular momentum / Azimuthal quantum number -> shape of the orbital (e.g. s,p,d,f)
int m = 0; // Magnetic quantum number -> orientation of the orbital in space -> values in [-l, l]

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mode);

// Shader reading utility
std::string readFile(const char* filePath) {
    std::string content;
    std::ifstream fileStream(filePath, std::ios::in);
    if(!fileStream.is_open()) {
        std::cerr << "Could not read file " << filePath << ". File does not exist." << std::endl;
        return "";
    }
    std::string line = "";
    while(!fileStream.eof()) {
        std::getline(fileStream, line);
        content.append(line + "\n");
    }
    fileStream.close();
    return content;
}

GLuint LoadShaders(const char * vertex_file_path,const char * fragment_file_path){
    // Create the shaders
    GLuint VertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint FragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);

    // Read the Vertex Shader code from the file
    std::string VertexShaderCode = readFile(vertex_file_path);
    std::string FragmentShaderCode = readFile(fragment_file_path);

    GLint Result = GL_FALSE;
    int InfoLogLength;

    // Compile Vertex Shader
    printf("Compiling shader : %s\n", vertex_file_path);
    char const * VertexSourcePointer = VertexShaderCode.c_str();
    glShaderSource(VertexShaderID, 1, &VertexSourcePointer , NULL);
    glCompileShader(VertexShaderID);

    // Check Vertex Shader
    glGetShaderiv(VertexShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(VertexShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> VertexShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(VertexShaderID, InfoLogLength, NULL, &VertexShaderErrorMessage[0]);
        printf("%s\n", &VertexShaderErrorMessage[0]);
    }

    // Compile Fragment Shader
    printf("Compiling shader : %s\n", fragment_file_path);
    char const * FragmentSourcePointer = FragmentShaderCode.c_str();
    glShaderSource(FragmentShaderID, 1, &FragmentSourcePointer , NULL);
    glCompileShader(FragmentShaderID);

    // Check Fragment Shader
    glGetShaderiv(FragmentShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(FragmentShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){ // catch errors with fragement shader
        std::vector<char> FragmentShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(FragmentShaderID, InfoLogLength, NULL, &FragmentShaderErrorMessage[0]);
        printf("%s\n", &FragmentShaderErrorMessage[0]);
    }

    // Link the program
    printf("Linking program\n");
    GLuint ProgramID = glCreateProgram();
    glAttachShader(ProgramID, VertexShaderID);
    glAttachShader(ProgramID, FragmentShaderID);
    glLinkProgram(ProgramID);

    // Check the program
    glGetProgramiv(ProgramID, GL_LINK_STATUS, &Result);
    glGetProgramiv(ProgramID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> ProgramErrorMessage(InfoLogLength+1);
        glGetProgramInfoLog(ProgramID, InfoLogLength, NULL, &ProgramErrorMessage[0]);
        printf("%s\n", &ProgramErrorMessage[0]);
    }
    
    glDetachShader(ProgramID, VertexShaderID);
    glDetachShader(ProgramID, FragmentShaderID);
    
    glDeleteShader(VertexShaderID);
    glDeleteShader(FragmentShaderID);

    return ProgramID;
}


int main()
{
    // Init GLFW
    glfwInit();
    // Set all the required options for GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

    // Create a GLFWwindow object that we can use for GLFW's functions
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Quantum Orbitals", nullptr, nullptr);
    if (window == nullptr)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // Set the required callback functions
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // GLFW Options
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Set this to true so GLEW knows to use a modern approach to retrieving function pointers and extensions
    glewExperimental = GL_TRUE;
    // Initialize GLEW to setup the OpenGL Function pointers
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }
    
    std::cout << "============================================" << std::endl;
    std::cout << "Quantum Orbital Renderer" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD: Move Camera" << std::endl;
    std::cout << "  Mouse: Look Around" << std::endl;
    std::cout << "  UP/DOWN:    Increase/Decrease n (Principal)" << std::endl;
    std::cout << "  RIGHT/LEFT: Increase/Decrease l (Azimuthal)" << std::endl;
    std::cout << "  ./,:        Increase/Decrease m (Magnetic)" << std::endl;
    std::cout << "  ESC: Exit" << std::endl;
    std::cout << "============================================" << std::endl;

    // Define the viewport dimensions
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);  
    glViewport(0, 0, width, height);


    GLuint shaderProgram = LoadShaders("../shaders/orbital.vert", "../shaders/orbital.frag");


    // Set up vertex data (and buffer(s)) and attribute pointers
    GLfloat vertices[] = {
        // Positions
         1.0f,  1.0f, 0.0f,  // Top Right
         1.0f, -1.0f, 0.0f,  // Bottom Right
        -1.0f, -1.0f, 0.0f,  // Bottom Left
        -1.0f,  1.0f, 0.0f   // Top Left 
    };
    GLuint indices[] = {  // Note that we start from 0
        0, 1, 3,  // First Triangle
        1, 2, 3   // Second Triangle
    };
    GLuint VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0); // Unbind VAO


    // Game loop
    while (!glfwWindowShouldClose(window))
    {
        // Calculate deltatime of current frame
        GLfloat currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Check if any events have been activiated (key pressed, mouse moved etc.) and call corresponding response functions
        glfwPollEvents();

        // Render
        // Clear the colorbuffer
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Draw the triangle
        glUseProgram(shaderProgram);

        // Uniforms for camera/time/orbital quantum numbers
        GLint timeLoc = glGetUniformLocation(shaderProgram, "iTime");
        glUniform1f(timeLoc, currentFrame);
        
        GLint resolutionLoc = glGetUniformLocation(shaderProgram, "iResolution"); 
        glUniform3f(resolutionLoc, (float)width, (float)height, 1.0f);

        // Camera Uniforms - pass pos and lookAt direction directly
        GLint camPosLoc = glGetUniformLocation(shaderProgram, "iCameraPos");
        glUniform3f(camPosLoc, cameraPos.x, cameraPos.y, cameraPos.z);

        GLint camDirLoc = glGetUniformLocation(shaderProgram, "iCameraDir");
        glUniform3f(camDirLoc, cameraFront.x, cameraFront.y, cameraFront.z);
        
        GLint camUpLoc = glGetUniformLocation(shaderProgram, "iCameraUp");
        glUniform3f(camUpLoc, cameraUp.x, cameraUp.y, cameraUp.z);


        GLint nLoc = glGetUniformLocation(shaderProgram, "n");
        glUniform1i(nLoc, n);
        
        GLint lLoc = glGetUniformLocation(shaderProgram, "l");
        glUniform1i(lLoc, l);
        
        GLint mLoc = glGetUniformLocation(shaderProgram, "m");
        glUniform1i(mLoc, m);

        // Effective orbital radius for optimization (approx 10 * n^2)
        // Pass to shader to limit raymarching distance
        float rMax = 10.0f * (float)(n * n);
        GLint rMaxLoc = glGetUniformLocation(shaderProgram, "uRMax");
        glUniform1f(rMaxLoc, rMax);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        // Swap the screen buffers
        glfwSwapBuffers(window);
    }
    // Proper de-allocation of resources
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    // Terminate GLFW, clearing any resources allocated by GLFW.
    glfwTerminate();
    return 0;
}

// Is called whenever a key is pressed/released via GLFW
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);
    
    // Orbital Selection Controls
    // n: Principle Quantum Number
    if (key == GLFW_KEY_UP && action == GLFW_PRESS) {
        n++;
    }
    if (key == GLFW_KEY_DOWN && action == GLFW_PRESS) {
        if (n > 1) n--;
    }
    
    // l: Azimuthal Quantum Number (0 <= l < n)
    if (key == GLFW_KEY_RIGHT && action == GLFW_PRESS) {
        if (l < n - 1) l++;
    }
    if (key == GLFW_KEY_LEFT && action == GLFW_PRESS) {
        if (l > 0) l--;
    }

    // m: Magnetic Quantum Number (|m| <= l)
    if (key == GLFW_KEY_PERIOD && action == GLFW_PRESS) { // >
        if (m < l) m++;
    }
    if (key == GLFW_KEY_COMMA && action == GLFW_PRESS) { // <
        if (m > -l) m--;
    }

    // Validate quantum constraints automatically if n changes
    if (l >= n) l = n - 1;
    if (abs(m) > l) m = (m > 0) ? l : -l;

    // Print current state
    if (action == GLFW_PRESS && (key == GLFW_KEY_UP || key == GLFW_KEY_DOWN || 
        key == GLFW_KEY_RIGHT || key == GLFW_KEY_LEFT || 
        key == GLFW_KEY_PERIOD || key == GLFW_KEY_COMMA)) 
    {
        std::cout << "State: n=" << n << ", l=" << l << ", m=" << m << std::endl;
    }

    if (key == GLFW_KEY_W && action == GLFW_PRESS)
        cameraPos += cameraFront * 0.5f;
    if (key == GLFW_KEY_S && action == GLFW_PRESS)
        cameraPos -= cameraFront * 0.5f;
    if (key == GLFW_KEY_A && action == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * 0.5f;
    if (key == GLFW_KEY_D && action == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * 0.5f;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    if (fov >= 1.0f && fov <= 45.0f)
        fov -= yoffset;
    if (fov <= 1.0f)
        fov = 1.0f;
    if (fov >= 45.0f)
        fov = 45.0f;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}
