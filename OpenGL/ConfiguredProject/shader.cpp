#include "shader.h"

/*
const GLchar* fragmentShaderSrc =
"uniform sampler2D u_Texture;       " \
"varying vec2 v_TexCoord;           " \
"uniform vec3 u_ViewPos;            " \
"uniform mat4 u_View;               " \
"                                   " \
"vec3 lightPos = vec3(10,10,10);    " \
"vec3 diffuseColor = vec3(1,1,1);   " \
"vec3 specularColor = vec3 (1,1,1); " \
"                                   " \
"varying vec3 v_Normal;             " \
"varying vec3 v_FragPos;            " \
"								    " \
"void main()                        " \
"{                                  " \
"vec3 N = normalize(v_Normal);      " \
"vec3 lightDir = normalize(lightPos - v_FragPos);   " \
"float diff = max(dot(N, lightDir), 0.0);           " \
"vec3 diffuse = diffuseColor * diff;                " \
"                                                   " \
"vec3 viewDir = normalize(u_ViewPos - v_FragPos);   " \
"vec3 reflectDir = reflect(-lightDir,N);            " \
"float spec = pow (max(dot(viewDir, reflectDir), 0.0),32);" \
"vec3 specular = spec * specularColor;              " \
"                                                   " \
"vec4 viewPos = inverse(u_View) * vec4 (0,0,0,1);   " \
""\
"vec4 tex = texture2D (u_Texture, v_TexCoord);      " \
"vec3 lighting = diffuse + specular;                " \
"gl_FragColor = vec4(lighting,1)* tex;              " \
"}									";

const GLchar* vertexShaderSrc =
"attribute vec3 a_Position;             " \
"attribute vec2 a_TexCoord;             " \
"attribute vec3 a_Normal;               " \
"uniform mat4 u_Projection;             " \
"uniform mat4 u_Model;                  " \
"                                       " \
"varying vec3 v_FragPos;                " \
"varying vec3 v_Normal;                 " \
"varying vec2 v_TexCoord;               " \
"void main()                            " \
"{                                      " \
" gl_Position = u_Projection * u_Model * vec4(a_Position, 1.0); " \
"v_TexCoord = a_TexCoord;               " \
"                                       " \
"v_Normal = mat3(u_Model) * a_Normal;   " \
"v_FragPos = vec3(u_Model * vec4(a_Position, 1.0));" \
"}                                      ";
*/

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
	throw(errno);
}

Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
	std::string vertexCode = get_file_contents(vertexPath);
	std::string fragmentCode = get_file_contents(fragmentPath);

	const char* vertexSource = vertexCode.c_str();
	const char* fragmentSource = fragmentCode.c_str();

	// Vertex Shader
	GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexSource, NULL);
	glCompileShader(vertexShader);
	compileError(vertexShader, "Vertex");

	// Fragment Shader
	GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
	glCompileShader(fragmentShader);
	compileError(fragmentShader, "Fragment");

	// Initialise shader program
	id = glCreateProgram();

	// attach both vertex and fragment shader into ShaderProgram
	glAttachShader(id, vertexShader);
	glAttachShader(id, fragmentShader);

	// link shaders into shaderprogram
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

	//if (type != "PROGRAM")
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

/*
GLuint Shader::VertexShader()
{
	// Load and compile vertex shader
	GLuint vertexShaderId = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShaderId, 1, &vertexShaderSrc, NULL);
	glCompileShader(vertexShaderId);
	GLint success = 0;
	glGetShaderiv(vertexShaderId, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		throw std::exception();
	}

	return vertexShaderId;
}

GLuint Shader::FragmentShader()
{
	// Load and compile fragment shader
	GLuint fragmentShaderId = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShaderId, 1, &fragmentShaderSrc, NULL);
	glCompileShader(fragmentShaderId);
	GLint success = 0;
	glGetShaderiv(fragmentShaderId, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		throw std::exception();
	}

	return fragmentShaderId;
}
*/