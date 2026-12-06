// SPDX-License-Identifier: MIT

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <iostream>
#include <exception>

#include "host/glfwHost.h"

int main()
{
    try
    {
        monsterCatVisualizerOpenGL::host::GlfwHost host;

        return host.run(
            monsterCatVisualizer::models::VisualizerConfig::getDefaults(),
            [](GLFWwindow* sharedWindow)
            {
                glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

                return glfwCreateWindow(
                    1280, 720,
                    "MonsterCatVisualizer",
                    nullptr, sharedWindow);
            },
            [](GLFWwindow* window)
            {
                glfwSetKeyCallback(window,
                    [](GLFWwindow* window, int key, int, int action, int)
                    {
                        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
                            glfwSetWindowShouldClose(window, GLFW_TRUE);
                    });
            });
    }
    catch (const std::exception& error)
    {
        std::cerr << "MonsterCatVisualizer: " << error.what() << std::endl;
        return 1;
    }
}
