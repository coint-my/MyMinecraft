#pragma once

#include "vector"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "gl/glew.h"
#include "MyPrimitiveCube.h"
#include "MySimpleRayCast.h"

class MyTestInstance
{
private:
    int indCub;
    GLuint VBO;

    MyPrimitiveCube cub;
    MySimpleRayCast rayCast;

	std::vector<glm::mat4> listInstance;

    void myInitVBO()
    {
        glGenBuffers(1, &VBO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, listInstance.size() * sizeof(glm::mat4), listInstance.data(),
            GL_STATIC_DRAW);
    }
public:
    ~MyTestInstance()
    {
        if (VBO) glDeleteBuffers(1, &VBO);

        listInstance.clear();

        std::cout << "delete TestInstance" << std::endl;
    }

	const int INSTANCE_COUNT = 1000;

    inline GLuint myGetVAO() const { return cub.myGetVAO(); }

    inline int myGetIndexCub() const { return indCub; }

    inline glm::mat4 myGetMatrixSelectCub(const int _index) const { return listInstance[indCub]; }

    void myUpdateMatrixShader()
    {
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, listInstance.size() * sizeof(glm::mat4),
            listInstance.data());
    }

	void myInitialize(GLFWwindow* _window, const MyCameraFly& _cameraFly)
	{
        indCub = -1;
        cub.myInitialize();
        int y = 0, z = 0;
        for (int i = 0; i < INSTANCE_COUNT; i++)
        {
            if (i % 100 == 0) { y++; z = 0; }
            glm::vec3 pos = glm::vec3((i % 10) * 1, y, (z / 10) * 1);
            z++;

            glm::mat4 model = glm::translate(glm::mat4(1.0f), pos);
            listInstance.push_back(model);
        }

        myInitVBO();

        glBindVertexArray(cub.myGetVAO());
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        std::size_t vec4Size = sizeof(glm::vec4);

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)0);

        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(vec4Size));

        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(2 * vec4Size));

        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(3 * vec4Size));

        glVertexAttribDivisor(3, 1);
        glVertexAttribDivisor(4, 1);
        glVertexAttribDivisor(5, 1);
        glVertexAttribDivisor(6, 1);

        myUpdateMatrixShader();
	}

    void myUpdate(const GLfloat _deltaTime, const MyCameraFly& _cameraFly)
    {
        indCub = rayCast.myUpdate(listInstance, _cameraFly);
    }
};