#include "shader.h"

std::string get_file_contents(const char* filename)
{
	std::ifstream in(filename, std::ios::binary);
	if (in)
	{
		std::string contents;
		in.seekg(0, std::ios::end);
		contents.resize(in.tellg());
		in.seekg(0, std::ios::beg);
		in.read(&contents[0], contents.size());
		in.close();
		return(contents);
	}
	std::cout << "Could not open file: " << filename << std::endl;
	throw(errno);
}

// Pastes the named file in place of each #include "file" line
static std::string expandIncludes(std::string src)
{
	const std::string tag = "#include \"";
	size_t at;
	while ((at = src.find(tag)) != std::string::npos)
	{
		size_t start = at + tag.size();
		size_t end = src.find('"', start);
		std::string file = src.substr(start, end - start);
		src.replace(at, end + 1 - at, get_file_contents(file.c_str()));
	}
	return src;
}

Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
	std::string vertexCode = get_file_contents(vertexPath);
	std::string fragmentCode = expandIncludes(get_file_contents(fragmentPath));

	const char* vertexSource = vertexCode.c_str();
	const char* fragmentSource = fragmentCode.c_str();

	GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexSource, NULL);
	glCompileShader(vertexShader);
	compileError(vertexShader, "Vertex");

	GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
	glCompileShader(fragmentShader);
	compileError(fragmentShader, "Fragment");

	id = glCreateProgram();
	glAttachShader(id, vertexShader);
	glAttachShader(id, fragmentShader);
	glLinkProgram(id);
	compileError(id, "Program");

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);
}

void Shader::Activate()
{
	glUseProgram(id);
}

Shader::~Shader()
{
	glDeleteProgram(id);
}

void Shader::compileError(unsigned int shader, const char* type)
{
	GLint hasCompiled;
	char infoLog[1024];

	if (strcmp(type, "Program") != 0)
	{
		glGetShaderiv(shader, GL_COMPILE_STATUS, &hasCompiled);
		if (hasCompiled == GL_FALSE)
		{
			glGetShaderInfoLog(shader, 1024, NULL, infoLog);
			std::cout << "Shader Compile Error: " << type << "\n" << infoLog << std::endl;
		}
	}
	else
	{
		glGetProgramiv(shader, GL_LINK_STATUS, &hasCompiled);
		if (hasCompiled == GL_FALSE)
		{
			glGetProgramInfoLog(shader, 1024, NULL, infoLog);
			std::cout << "Shader Linking Error: " << type << "\n" << infoLog << std::endl;
		}
	}
}