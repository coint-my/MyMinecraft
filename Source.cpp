#include "iostream"

#define GLEW_STATIC
#pragma comment(lib, "gl_lib/opengl32.lib")
#pragma comment(lib, "gl_lib/glew32s.lib")
#pragma comment(lib, "gl_lib/glfw3.lib")

#include "gl/glew.h"
#include "gl/glfw3.h"
#include "MyCameraFly.h"
#include "MyShader.h"
#include "MyPrimitiveCube.h"
#include "MyTestInstace.h"
#include "MyTestShadow.h"
#include "MyOutlineShader.h"
#include "MyScreen.h"

//ширина и высота окна
int MyScrren::WID = 800;
int MyScrren::HEI = 600;
//окно OpenGL
GLFWwindow* window;
//камера полета
MyCameraFly cameraFly(0.0f, 0.0f, -1.0f);
//шейдер
MyShader shaderSimple;
MyShader shaderInstance;
//тестовый куб
MyPrimitiveCube testCube;
//тестовый инстанс
MyTestInstance testInstance;
//тест тени
MyTestShadow shadow;
//outline class
MyOutlineShader outline;

GLuint VAO, VBO;

float testVertex[] =
{
	-0.5f, -0.5f, 0,
	 0.0f,  0.5f, 0,
	 0.5f, -0.5f, 0
};

void myGenerateVao()
{
	const char* vertexShaderSource = R"(
	#version 330 core
	layout (location = 0) in vec3 aPos;

	uniform mat4 model;
	uniform mat4 view;
	uniform mat4 projection;
	
	out vec3 pos;
	
	void main()
	{
		gl_Position = projection * view * model * vec4(aPos, 1.0);
		pos = aPos;
	}
	)";

	const char* fragmentShaderSource = R"(
	#version 330 core
	out vec4 FragColor;
	in vec3 pos;

	void main()
	{
		FragColor = vec4(pos.xyz, 1.0);
	}
	)";
	//----------------------------------------
	shaderSimple = MyShader("shader/selfShaderV.txt", "shader/selfShaderF.txt");
	shaderInstance = MyShader("shader/instanceShaderV.txt", "shader/simpleShaderF.txt");
	//---------------------------------------
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);

	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(testVertex), testVertex, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_TRUE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	/*shaderSimple.use();
	shaderSimple.setMat4("projection", cameraFly.myGetPerspective(WID, HEI));
	shaderSimple.setMat4("view", cameraFly.myGetViewMatrix());
	shaderSimple.setMat4("model", glm::mat4(1));*/

	testCube.myInitialize();
	testInstance.myInitialize(window, cameraFly);
	shadow.myInitialize();
	outline.myInitialize(testCube.myGetVAO());

	glEnable(GL_DEPTH_TEST);
}

void myEventKey(GLFWwindow* _window, int _key, int _scancode, int _action, int _mode)
{
	if (_key == GLFW_KEY_ESCAPE && _action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	cameraFly.myEventKey(_window, _key, _scancode, _action, _mode);

	//printf("key = {%i}, action = {%i}\n", _scancode, _action);
}

void myEventMouseButton(GLFWwindow* _window, int _button, int _action, int _mods)
{
	cameraFly.myEventMouseButton(_window, _button, _action, _mods);
}

void myEventMouseMove(GLFWwindow* _window, double _xpos, double _ypos)
{
	//printf("move x = {%.1f} y = {%.1f} \n", _xpos, _ypos);
	cameraFly.myEventMouseMove(_window, _xpos, _ypos);
}

void myEventMouseScroll(GLFWwindow* _window, double _xoffset, double _yoffset)
{
	cameraFly.myEventMouseScroll(_window, _xoffset, _yoffset);
}

void myRender()
{
	//----------------test shadow
	shadow.myUpdateMatrixLight(cameraFly);

	glBindVertexArray(testInstance.myGetVAO());
	glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0, testInstance.INSTANCE_COUNT);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindVertexArray(0);
	//----------------test shadow

	glViewport(0, 0, MyScrren::WID, MyScrren::HEI);
	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	cameraFly.myUpdateCamera();
	testInstance.myUpdate(cameraFly.myGetDeltaTime(), cameraFly);

	// Create transformations
	glm::mat4 view = cameraFly.myGetViewMatrix();
	glm::mat4 projection = cameraFly.myGetPerspective();
	
	//---------shadow
	shadow.myActivateShadowTexture(shaderInstance);
	//---------shadow
	
	//---------Draw Instance
	shaderInstance.use();
	shaderInstance.setMat4("view", view);
	shaderInstance.setMat4("projection", projection);
	shaderInstance.setVec3("viewPos", cameraFly.myGetPosition());
	shaderInstance.setMat4("lightSpaceMatrix", shadow.myGetSpaceMatrix());

	// GL_CW (Clockwise): Обход вершин по часовой стрелке = передняя грань
	glFrontFace(GL_CCW);

	// 3. Указываем, какие грани отсекать (обычно задние)
	glCullFace(GL_BACK); // Или GL_FRONT, если задали GL_CW и хотите отсекать то, что увидите
	glBindVertexArray(testInstance.myGetVAO());
	glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0, testInstance.INSTANCE_COUNT);
	//---------End Draw Instance

	//---------test end stencil
	if (testInstance.myGetIndexCub() > -1)
	{
		outline.myUpdateMatrix(testInstance.myGetMatrixSelectCub(testInstance.myGetIndexCub()));

		outline.myRenderOutline(cameraFly);
	}
	//---------Draw cube crosshair
	shaderSimple.use();

	glBindVertexArray(testCube.myGetVAO());
	glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);

	glBindVertexArray(0);
	glUseProgram(0);
}

void myRefreshViewport(GLFWwindow* _window, int _width, int _height)
{
	glViewport(0, 0, _width, _height);

	MyScrren::WID = _width;
	MyScrren::HEI = _height;

	cameraFly.myGetPerspective();
}

int main()
{
	//Инициализация GLFW
	glfwInit();
	//Задается минимальная требуемая версия OpenGL. 
	//Мажорная 
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	//Минорная
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	//Установка профайла для которого создается контекст
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	//Выключение возможности изменения размера окна
	glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
	//буфер трафарета
	glfwWindowHint(GLFW_STENCIL_BITS, 8);
	//создание окна
	window = glfwCreateWindow(MyScrren::WID, MyScrren::HEI, "OpenGL test Minecraft", nullptr, nullptr);
	//место создания окна
	glfwSetWindowPos(window, 300, 100);

	if (window == nullptr)
	{
		std::cout << "Не удалось создать окно opengl" << std::endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glewExperimental = GL_TRUE;

	if (glewInit() != GLEW_OK)
	{
		std::cout << "Не удалось инициализировать GLEW" << std::endl;
		return -1;
	}

	int width, height;
	glfwGetFramebufferSize(window, &width, &height);

	glfwSetKeyCallback(window, myEventKey);
	glfwSetCursorPosCallback(window, myEventMouseMove);
	glfwSetMouseButtonCallback(window, myEventMouseButton);
	glfwSetScrollCallback(window, myEventMouseScroll);

	glViewport(0, 0, width, height);
	glfwSetFramebufferSizeCallback(window, myRefreshViewport);

	myGenerateVao();
	glEnable(GL_BLEND);
	// 1. Включаем отсечение задних граней (опционально, но часто используется)
	glEnable(GL_CULL_FACE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();

		myRender();

		glfwSwapBuffers(window);
	}

	glfwTerminate();
	return 0;
}