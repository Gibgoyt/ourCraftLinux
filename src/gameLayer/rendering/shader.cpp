#include "rendering/shader.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>

// Helper function to check OpenGL errors
void checkGLError(const char* operation) {
	GLenum error = glGetError();
	if (error != GL_NO_ERROR) {
		std::cout << "OpenGL Error after " << operation << ": " << error << " (0x" << std::hex << error << ")\n";
	}
}

GLint createShaderFromData(const char* data, GLenum shaderType)
{
	const char* shaderTypeName = (shaderType == GL_VERTEX_SHADER) ? "VERTEX" :
								 (shaderType == GL_FRAGMENT_SHADER) ? "FRAGMENT" :
								 (shaderType == GL_GEOMETRY_SHADER) ? "GEOMETRY" : "UNKNOWN";

	std::cout << "Compiling " << shaderTypeName << " shader...\n";

	GLuint shaderId = glCreateShader(shaderType);
	checkGLError("glCreateShader");

	if (shaderId == 0) {
		std::cout << "Failed to create shader object for type " << shaderTypeName << "\n";
		return 0;
	}

	glShaderSource(shaderId, 1, &data, nullptr);
	checkGLError("glShaderSource");

	glCompileShader(shaderId);
	checkGLError("glCompileShader");

	GLint rezult = 0;
	glGetShaderiv(shaderId, GL_COMPILE_STATUS, &rezult);

	if (!rezult)
	{
		std::cout << "SHADER COMPILATION FAILED for " << shaderTypeName << " shader\n";
		char* message = 0;
		int   l = 0;

		glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &l);

		if (l > 1)
		{
			message = new char[l];

			glGetShaderInfoLog(shaderId, l, &l, message);

			if (l > 0) message[l - 1] = 0;

			std::cout << "=== SHADER SOURCE ===\n" << data << "\n";
			std::cout << "=== ERROR MESSAGE ===\n" << message << "\n";
			std::cout << "=== END ERROR ===\n";

			delete[] message;

		}
		else
		{
			std::cout << "=== SHADER SOURCE ===\n" << data << "\n";
			std::cout << "=== ERROR MESSAGE ===\nUnknown compilation error (no info log)\n";
			std::cout << "=== END ERROR ===\n";
		}

		glDeleteShader(shaderId);
		shaderId = 0;
		return shaderId;
	}
	else
	{
		std::cout << shaderTypeName << " shader compiled successfully\n";
	}

	return shaderId;

}

GLint createShaderFromFile(const char* source, GLenum shaderType, const char *extraCode = 0)
{
	std::ifstream file;
	file.open(source);

	if (!file.is_open())
	{
		std::cout << "Error opening file: " << source << "\n";
		std::cout << "  Current working directory: " << std::filesystem::current_path() << "\n";
		std::cout << "  File exists: " << (std::filesystem::exists(source) ? "YES" : "NO") << "\n";
		if (std::filesystem::exists(source)) {
			std::cout << "  File size: " << std::filesystem::file_size(source) << " bytes\n";
			std::cout << "  File permissions: " << std::oct << static_cast<unsigned int>(std::filesystem::status(source).permissions()) << std::dec << "\n";
		}
		std::cout << "  Absolute path: " << std::filesystem::absolute(source) << "\n";
		return 0;
	}

	if (extraCode)
	{
		file.seekg(0, std::ios::end);
		std::streamsize size = file.tellg(); // Get file size
		file.seekg(0, std::ios::beg); // Seek back to start
		std::string content(size, '\0'); // Preallocate string buffer
		file.read(&content[0], size); // Read directly into string

		//search content for the string #version and add the extraCode variable to the string in that point
		size_t pos = content.find("#version");
		if (pos != std::string::npos)
		{
			// Find the end of the line
			pos = content.find('\n', pos);
			if (pos != std::string::npos)
			{
				// Insert extraCode after the newline
				content.insert(pos + 1, extraCode);
			}
		}
		file.close();

		auto rez = createShaderFromData(content.c_str(), shaderType);
		return rez;
	}
	else
	{
		GLint size = 0;
		file.seekg(0, file.end);
		size = file.tellg();
		file.seekg(0, file.beg);

		char *fileContent = new char[size + 1] {};

		file.read(fileContent, size);


		file.close();

		auto rez = createShaderFromData(fileContent, shaderType);

		delete[] fileContent;

		return rez;
	}


}

bool Shader::loadShaderProgramFromFile(const char* vertexShader, const char* fragmentShader)
{
	std::cout << "\n=== LOADING SHADER PROGRAM ===\n";
	std::cout << "Vertex shader: " << vertexShader << "\n";
	std::cout << "Fragment shader: " << fragmentShader << "\n";

	auto vertexId = createShaderFromFile(vertexShader, GL_VERTEX_SHADER);

	if (vertexId == 0) {
		std::cout << "Failed to load vertex shader: " << vertexShader << "\n";
		return 0;
	}

	auto fragmentId = createShaderFromFile(fragmentShader, GL_FRAGMENT_SHADER);

	if (fragmentId == 0)
	{
		std::cout << "Failed to load fragment shader: " << fragmentShader << "\n";
		glDeleteShader(vertexId);
		return 0;
	}

	id = glCreateProgram();
	checkGLError("glCreateProgram");

	glAttachShader(id, vertexId);
	checkGLError("glAttachShader vertex");
	glAttachShader(id, fragmentId);
	checkGLError("glAttachShader fragment");

	std::cout << "Linking shader program...\n";
	glLinkProgram(id);
	checkGLError("glLinkProgram");

	glDeleteShader(vertexId);
	glDeleteShader(fragmentId);

	GLint info = 0;
	glGetProgramiv(id, GL_LINK_STATUS, &info);

	if (info != GL_TRUE)
	{
		std::cout << "SHADER PROGRAM LINK FAILED\n";
		char* message = 0;
		int   l = 0;

		glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);

		if (l > 1) {
			message = new char[l];
			glGetProgramInfoLog(id, l, &l, message);
			if (l > 0) message[l - 1] = 0;
			std::cout << "=== LINK ERROR MESSAGE ===\n" << message << "\n=== END LINK ERROR ===\n";
			delete[] message;
		} else {
			std::cout << "No link error message available\n";
		}

		glDeleteProgram(id);
		id = 0;
		return 0;
	}

	std::cout << "Shader program linked successfully\n";

	glValidateProgram(id);
	checkGLError("glValidateProgram");

	// Check validation status
	GLint validationStatus = 0;
	glGetProgramiv(id, GL_VALIDATE_STATUS, &validationStatus);
	if (validationStatus != GL_TRUE) {
		std::cout << "WARNING: Shader program validation failed\n";
		char* message = 0;
		int l = 0;
		glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);
		if (l > 1) {
			message = new char[l];
			glGetProgramInfoLog(id, l, &l, message);
			if (l > 0) message[l - 1] = 0;
			std::cout << "=== VALIDATION WARNING ===\n" << message << "\n=== END VALIDATION ===\n";
			delete[] message;
		}
	} else {
		std::cout << "Shader program validation passed\n";
	}

	std::cout << "=== SHADER PROGRAM LOADED SUCCESSFULLY ===\n\n";
	return true;
}

bool Shader::loadShaderProgramFromFile(const char* vertexShader, const char* geometryShader, const char* fragmentShader)
{

	auto vertexId = createShaderFromFile(vertexShader, GL_VERTEX_SHADER);
	auto geometryId = createShaderFromFile(geometryShader, GL_GEOMETRY_SHADER);
	auto fragmentId = createShaderFromFile(fragmentShader, GL_FRAGMENT_SHADER);

	if (vertexId == 0 || fragmentId == 0 || geometryId == 0)
	{
		return 0;
	}

	id = glCreateProgram();

	glAttachShader(id, vertexId);
	glAttachShader(id, geometryId);
	glAttachShader(id, fragmentId);

	glLinkProgram(id);

	glDeleteShader(vertexId);
	glDeleteShader(geometryId);
	glDeleteShader(fragmentId);

	GLint info = 0;
	glGetProgramiv(id, GL_LINK_STATUS, &info);

	if (info != GL_TRUE)
	{
		char* message = 0;
		int   l = 0;

		glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);

		message = new char[l];

		glGetProgramInfoLog(id, l, &l, message);

		std::cout << "Link error: " << message << "\n";

		delete[] message;

		glDeleteProgram(id);
		id = 0;
		return 0;
	}

	glValidateProgram(id);

	return true;
}

bool Shader::loadShaderProgramFromFileAndAddCode(const char *vertexShader, const char *fragmentShader, const char *codeToAdd)
{

	auto vertexId = createShaderFromFile(vertexShader, GL_VERTEX_SHADER, codeToAdd);

	if (vertexId == 0) { return 0; }

	auto fragmentId = createShaderFromFile(fragmentShader, GL_FRAGMENT_SHADER, codeToAdd);

	if (fragmentId == 0)
	{
		glDeleteShader(vertexId);
		return 0;
	}

	id = glCreateProgram();

	glAttachShader(id, vertexId);
	glAttachShader(id, fragmentId);

	glLinkProgram(id);

	glDeleteShader(vertexId);
	glDeleteShader(fragmentId);

	GLint info = 0;
	glGetProgramiv(id, GL_LINK_STATUS, &info);

	if (info != GL_TRUE)
	{
		char *message = 0;
		int   l = 0;

		glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);

		message = new char[l];

		glGetProgramInfoLog(id, l, &l, message);

		std::cout << "Link error: " << message << "\n";

		delete[] message;

		glDeleteProgram(id);
		id = 0;
		return 0;
	}

	glValidateProgram(id);

	return true;
}

void Shader::bind()
{
	glUseProgram(id);
}

void Shader::clear()
{
	glDeleteProgram(id);
	id = 0;
}

GLint Shader::getUniform(const char* name)
{
	return ::getUniform(id, name);
}

GLint Shader::getUniformSubroutine(GLenum shaderType, const char* name)
{
	return ::getUniformSubroutine(id, shaderType, name);
}

GLuint Shader::getUniformBlock(const char* name)
{
	return ::getUniformBlock(id, name);
}

GLuint Shader::getUniformSubroutineIndex(GLenum shaderType, const char* name)
{
	return ::getUniformSubroutineIndex(id, shaderType, name);
}

GLuint Shader::getStorageBlockIndex(const char* name)
{
	return ::getStorageBlockIndex(id, name);
}

GLint getUniformSubroutine(GLuint id, GLenum shaderType, const char* name)
{
	GLint uniform = glGetSubroutineUniformLocation(id, shaderType, name);
	if (uniform == -1)
	{
		std::cout << "uniform subroutine error " << name << "\n";
	}
	return uniform;
};

GLint getUniform(GLuint id, const char* name)
{
	if (id == 0) {
		std::cout << "uniform error " << name << " - invalid shader program (id=0)\n";
		return -1;
	}

	GLint uniform = glGetUniformLocation(id, name);
	if (uniform == -1)
	{
		std::cout << "uniform error " << name << " - not found in program " << id << "\n";
	}
	return uniform;
};

GLuint getUniformBlock(GLuint id, const char* name)
{
	GLuint uniform = glGetUniformBlockIndex(id, name);
	if (uniform == GL_INVALID_INDEX)
	{
		std::cout << "uniform block error " << name << "\n";
	}
	return uniform;
};

GLuint getUniformSubroutineIndex(GLuint id, GLenum shaderType, const char* name)
{
	GLuint uniform = glGetSubroutineIndex(id, shaderType, name);
	if (uniform == GL_INVALID_INDEX)
	{
		std::cout << "uniform subroutine index error " << name << "\n";
	}
	return uniform;
};

GLuint getStorageBlockIndex(GLuint id, const char* name)
{
	if (id == 0) {
		std::cout << "storage block index error " << name << " - invalid shader program (id=0)\n";
		return GL_INVALID_INDEX;
	}

	GLuint uniform = glGetProgramResourceIndex(id, GL_SHADER_STORAGE_BLOCK, name);
	if (uniform == GL_INVALID_INDEX)
	{
		std::cout << "storage block index error " << name << " - not found in program " << id << "\n";
	}
	return uniform;
};