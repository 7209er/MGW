#pragma once

#include <glad/glad.h>
#include <glfw/glfw3.h>

/*
  __  __  _______          __           __  __          _____           _           _           __          __                              
 |  \/  |/ ____\ \        / /          |  \/  |        / ____|         | |         (_)          \ \        / /                              
 | \  / | |  __ \ \  /\  / /   ______  | \  / |_   _  | |  __ _ __ __ _| |__  _ __  _  ___ ___   \ \  /\  / / __ __ _ _ __  _ __   ___ _ __ 
 | |\/| | | |_ | \ \/  \/ /   |______| | |\/| | | | | | | |_ | '__/ _` | '_ \| '_ \| |/ __/ __|   \ \/  \/ / '__/ _` | '_ \| '_ \ / _ \ '__|
 | |  | | |__| |  \  /\  /             | |  | | |_| | | |__| | | | (_| | | | | |_) | | (__\__ \    \  /\  /| | | (_| | |_) | |_) |  __/ |   
 |_|  |_|\_____|   \/  \/              |_|  |_|\__, |  \_____|_|  \__,_|_| |_| .__/|_|\___|___/     \/  \/ |_|  \__,_| .__/| .__/ \___|_|   
                                                __/ |                        | |                                     | |   | |              
                                               |___/                         |_|                                     |_|   |_|              
*/

/*
	MGW is a simple one-header wrapper for using OpenGL through GLFW and GLAD.
	It is intended to quickly get a graphical application running by freeing
	you of writing the always same boilderplate code.
	This header provides a simple Context and Shader class. The fields
	window/id hold the IDs of the corresponding GLFW/OpenGL objects. Through
	them you can easily write your graphics code in your own files, while not
	having to worry about shader creation and etc.
	
	I use this header to get a basic context running and then alter the classes
	to fit the projects needs. I use it mostly for algorithm or mathematical
	functions visualization, it's not intended for game-developing (besides maybe
	pong or tetris).
*/

/*
	Now follow some basic setup informations for OpenGL/GLFW/GLAD on Windows:

	- Make sure you link with opengl32.lib and glfw3.lib
	- Include glad.h before glfw3.h in your project
	- Make glad.c available
*/


namespace MGW {

	void framebuffer_size_callback(GLFWwindow* window, int width, int height);
	
	// While first creating the context, the functions createContext, makeCurrent and loadGLAD have to be called
	// in this order.
	class Context {
	public:
		static Context* active_context;

		GLFWwindow* window;
		int width, height;

		int createContext(int width, int height, const char* name) {
			glfwInit();
			glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
			glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
			glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

			window = glfwCreateWindow(width, height, name, NULL, NULL);
			if (window == NULL) {
				glfwTerminate();
				return -1;
			}

			return 0;
		}

		void makeCurrent() {
			glfwMakeContextCurrent(window);
			glfwSwapInterval(1);
			active_context = this;
		}


		int loadGLAD() {
			if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;
			return 0;
		}

		void setViewport(int width, int height) {
			this->width = width;
			this->height = height;
			glViewport(0, 0, width, height);

			glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
		}

		// Intented to function as a rendering loop condition. Returns false if the window should close.
		bool renderLoop() {
			glfwSwapBuffers(window);
			glfwPollEvents();
			return !glfwWindowShouldClose(window);

		}

		void termination() {
			glfwTerminate();
		}

	};

	class ShaderProgram {
	private:
		static unsigned int active_program;
	public:
		unsigned int id;
		unsigned int attrib_size, attrib_count;
		GLenum attrib_type;
		bool validAttribPointer;

		ShaderProgram(const char* vertexShaderSource, const char* fragmentShaderSource){
			validAttribPointer = false;

			unsigned int VAO, VBO, vertexShader, fragmentShader;
			glGenVertexArrays(1, &VAO);
			glBindVertexArray(VAO);
			glGenBuffers(1, &VBO);
			glBindBuffer(GL_ARRAY_BUFFER, VBO);

			vertexShader = glCreateShader(GL_VERTEX_SHADER);
			glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
			glCompileShader(vertexShader);

			fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
			glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
			glCompileShader(fragmentShader);

			id = glCreateProgram();

			glAttachShader(id, vertexShader);
			glAttachShader(id, fragmentShader);
			glLinkProgram(id);
			glUseProgram(id);
			glDeleteShader(vertexShader);
			glDeleteShader(fragmentShader);

			active_program = id;
		}

		void setAttributeData(GLenum type, unsigned int count, unsigned int size) {
			if (active_program != id) bindProgram();
			attrib_type = type;
			attrib_count = count;
			attrib_size = size;

			validAttribPointer = false;
		}

		void bindProgram() {
			glUseProgram(id);
			validAttribPointer = false;
		}

		void loadData(const void* data, unsigned int size) {
			if (active_program != id) bindProgram();
			if (!validAttribPointer) {
				glVertexAttribPointer(0, attrib_count, attrib_type, GL_FALSE, attrib_size, (void*)0);
				glEnableVertexAttribArray(0);
				validAttribPointer = true;
			}

			glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW);
		}

		void draw(GLenum mode, unsigned int first, unsigned int count) {
			if (active_program != id) bindProgram();
			glDrawArrays(mode, first, count);
		}

		int getUniformLocation(const char* name) {
			if (active_program != id) bindProgram();
			return glGetUniformLocation(id, name); // If name doesnt correspond to an active uniform variable, -1 is returned by glGetUniformLocation
		}
	};

	unsigned int ShaderProgram::active_program = 0;
	Context* Context::active_context = nullptr;

	void framebuffer_size_callback(GLFWwindow* window, int width, int height)
	{
		Context::active_context->width = width; Context::active_context->height = height;
		glViewport(0, 0, width, height);
	}
}