// SPDX-License-Identifier: MIT

#include "host/renderTarget.h"

#include <stdexcept>
#include <utility>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "utils/mathUtils.h"

namespace monsterCatVisualizerOpenGL::host
{

RenderTarget::RenderTarget(ViewportStatePtr viewportState)
    : m_viewportState(std::move(viewportState))
{
    if (!m_viewportState)
        throw std::invalid_argument("RenderTarget: empty viewport state");
}

RenderTarget::~RenderTarget()
{
    if (m_window)
        glfwDestroyWindow(m_window);
}

void RenderTarget::initializeWindow(const CreateWindowFunc& createWindow,
    const ConfigureWindowFunc& configureWindow,
    GLFWwindow* sharedWindow)
{
    if (m_window)
        throw std::logic_error("RenderTarget: window already initialized");

    m_window = createWindow(sharedWindow);

    if (!m_window)
        throw std::runtime_error("RenderTarget: glfwCreateWindow failed");

    if (configureWindow)
        configureWindow(m_window);

    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, &RenderTarget::framebufferSizeCallback);

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);
    setFramebufferSize(width, height);
}

void RenderTarget::initializeRendering(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage)
{
    if (!m_window || m_renderer)
        throw std::logic_error("RenderTarget: invalid rendering initialization");

    makeContextCurrent();

    if (gladLoadGL(glfwGetProcAddress) == 0)
        throw std::runtime_error("RenderTarget: could not initialize GLAD");

#ifdef MCV_ENABLE_PROFILING
    glfwSwapInterval(0);
#else
    glfwSwapInterval(1);
#endif

    m_renderer = std::make_unique<rendering::OpenGLRenderer>();
    m_renderer->initialize();

    for (std::size_t index = 0; index < static_cast<std::size_t>(utils::RenderLayer::Count); ++index)
    {
        const auto renderLayer = static_cast<utils::RenderLayer>(index);
        auto& renderObjectCreationStorage = renderObjectCreationLayersStorage.storage[index];

        for (const auto& renderObjectCreationFunc : renderObjectCreationStorage)
        {
            m_renderer->addRenderObject(renderObjectCreationFunc(), renderLayer);
        }

        renderObjectCreationStorage.clear();
    }

    m_previousSize = {-1, -1};
}

void RenderTarget::deinitializeRendering()
{
    if (m_renderer)
    {
        makeContextCurrent();
        m_renderer.reset();
    }

    if (m_window && glfwGetCurrentContext() == m_window)
        glfwMakeContextCurrent(nullptr);
}

bool RenderTarget::renderFrame(const TimeSample& timeSample)
{
    const auto currentSize = m_viewportState->getSize();
    if (!monsterCatVisualizer::utils::SpatialMathUtils::viewportSizeValid(
        currentSize.width, currentSize.height))
        return false;

    const bool viewportChanged = currentSize.width != m_previousSize.width ||
        currentSize.height != m_previousSize.height;

    if (timeSample.paused && !viewportChanged)
        return false;

    makeContextCurrent();

    if (viewportChanged)
    {
        m_renderer->resize(currentSize.width, currentSize.height);
        m_previousSize = currentSize;
    }

    const rendering::RenderFrameContext frame
    {
        timeSample.timeSeconds,
        currentSize.width,
        currentSize.height,
        monsterCatVisualizer::utils::SpatialMathUtils::viewportToRatio(
            currentSize.width, currentSize.height)
    };

    m_renderer->clearFrame();
    m_renderer->renderLayer(frame, utils::RenderLayer::Background);
    m_renderer->renderLayer(frame, utils::RenderLayer::Overlay);

    glfwSwapBuffers(m_window);
    return true;
}

void RenderTarget::makeContextCurrent()
{
    if (glfwGetCurrentContext() == m_window)
        return;

    glfwMakeContextCurrent(m_window);

    if (glfwGetCurrentContext() != m_window)
        throw std::runtime_error(
            "RenderTarget: could not make OpenGL context current");
}

void RenderTarget::framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* target = static_cast<RenderTarget*>(glfwGetWindowUserPointer(window));
    if (target)
        target->setFramebufferSize(width, height);
}

void RenderTarget::setFramebufferSize(int width, int height)
{
    m_viewportState->setSize({width, height});
}

} // namespace monsterCatVisualizerOpenGL::host
