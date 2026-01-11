#pragma once

#include "vector"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "gl/glew.h"
#include "MyPrimitiveCube.h"
#include "MySimpleRayCast.h"
#include "MyPhysix.h"
#include "MyTestFirstPerson.h"

class MyTestInstance
{
private:
    int indCub;
    GLuint VBO;

    MyPrimitiveCube cub;
    MySimpleRayCast rayCast;
    MyPhysix myPhysix;
public:
	std::vector<glm::mat4> listInstance;
private:
    std::vector<MyPhysix::PhysicsBody*> listPhysix;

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
        
        for (MyPhysix::PhysicsBody* ptr : listPhysix)
        {
            if ((*ptr).isStatic)
            {
                delete ptr;
                ptr = nullptr;
            }
        }
        auto new_end = std::remove(listPhysix.begin(), listPhysix.end(), nullptr);
        listPhysix.erase(new_end, listPhysix.end());

        std::cout << "delete TestInstance" << std::endl;
    }

	const int INSTANCE_COUNT = 16384;

    inline GLuint myGetVAO() const { return cub.myGetVAO(); }

    inline int myGetIndexCub() const { return indCub; }

    inline glm::mat4 myGetMatrixSelectCub(const int _index) const { return listInstance[indCub]; }

    void myUpdateMatrixShader()
    {
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, listInstance.size() * sizeof(glm::mat4),
            listInstance.data());
    }

	void myInitialize(GLFWwindow* _window, MyTestFirstPerson& _testPerson)
	{
        indCub = -1;
        cub.myInitialize();
        int y = 0, z = 0;

        for (int i = 0; i < INSTANCE_COUNT; i++)
        {
            MyPhysix::PhysicsBody* b = new MyPhysix::PhysicsBody;

            if (i % 100 == 0) { y++; z = 0; }
            glm::vec3 pos = glm::vec3((i % 50) * 1, sin(i % 50) * 1, (i / 50) * 1);
            z++;

            // transform
            b->position = { pos.x, pos.y, pos.z };
            b->collider.halfSize = glm::vec3(0.5f);
            // physics
            b->velocity = glm::vec3(0);
            b->isStatic = true;
            b->mass = 0.0f;
            b->friction = 0.1f;
            listPhysix.push_back(b);

            glm::mat4 model = glm::translate(glm::mat4(1.0f), b->position);
            listInstance.push_back(model);
        }

        myInitVBO();

        glBindVertexArray(cub.myGetVAO());
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        std::size_t vec4Size = sizeof(glm::vec4);

        /*glEnableVertexAttribArray(3);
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
        glVertexAttribDivisor(6, 1);*/

        myUpdateMatrixShader();
	}

    void myUpdate(const GLfloat _deltaTime, MyTestFirstPerson& _person, GLFWwindow* _window)
    {
        _person.UpdateCharacter(_person.player, listPhysix, _window, _person.camFps.myGetFront(),
            _person.camFps.myGetRight(), _deltaTime);

        indCub = rayCast.myUpdate(listInstance, _person.camFps);
    }
};