A Vulkan main loop in C revolves around **synchronizing the CPU and GPU across "frames in flight"** while polling OS window events, acquiring a swapchain image, recording commands, and presenting the result.

### Core Synchronization Primitives
Before entering the loop, you typically allocate resources for `MAX_FRAMES_IN_FLIGHT` (usually 2) so the CPU can record frame N+1 while the GPU renders frame N:
* **`VkFence` (CPU-GPU sync):** Blocks the CPU until the GPU finishes executing the previous command buffer for that frame slot. Created with `VK_FENCE_CREATE_SIGNALED_BIT` so the very first frame doesn't deadlock.
* **`VkSemaphore` (GPU-GPU sync):** Orders operations on the GPU queue. You need one semaphore for when the swapchain image is ready (`imageAvailable`) and one for when rendering finishes (`renderFinished`).

---

### C Main Loop Template
This example uses a standard `while` loop (compatible with GLFW or SDL) and assumes Vulkan 1.3+ dynamic rendering (or standard render passes):

```c
#define MAX_FRAMES_IN_FLIGHT 2

uint32_t currentFrame = 0;

while (!shouldClose) {
    // 1. Poll window events (e.g., glfwPollEvents() or SDL_PollEvent())
    poll_window_events();

    // 2. Wait for the GPU to finish the previous work using this frame's resources
    vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

    // 3. Acquire the next available image from the swapchain
    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(
        device,
        swapchain,
        UINT64_MAX,
        imageAvailableSemaphores[currentFrame], // Signaled when image is ready
        VK_NULL_HANDLE,
        &imageIndex
    );

    // Handle window resize / out-of-date swapchain before resetting the fence
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreate_swapchain();
        continue;
    }

    // Only reset the fence once we know we are submitting work
    vkResetFences(device, 1, &inFlightFences[currentFrame]);

    // 4. Reset and record the command buffer for this frame
    VkCommandBuffer cmd = commandBuffers[currentFrame];
    vkResetCommandBuffer(cmd, 0);

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(cmd, &beginInfo);

    // --- Record pipeline barriers, render pass / dynamic rendering, and draw calls here ---

    vkEndCommandBuffer(cmd);

    // 5. Submit the command buffer to the graphics queue
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &imageAvailableSemaphores[currentFrame],
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &renderFinishedSemaphores[currentFrame]
    };
    vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame]);

    // 6. Present the rendered image to the screen
    VkPresentInfoKHR presentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &renderFinishedSemaphores[currentFrame],
        .swapchainCount = 1,
        .pSwapchains = &swapchain,
        .pImageIndices = &imageIndex
    };
    result = vkQueuePresentKHR(presentQueue, &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized) {
        framebufferResized = false;
        recreate_swapchain();
    }

    // 7. Advance to the next frame-in-flight slot
    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

// Wait for the GPU to finish all queued work before destroying resources
vkDeviceWaitIdle(device);
```

### Key Details to Watch For
* **Resetting fences late:** Always call `vkResetFences` *after* `vkAcquireNextImageKHR` succeeds. If `vkAcquireNextImageKHR` returns `VK_ERROR_OUT_OF_DATE_KHR` and you `continue` early after resetting the fence, the next iteration will deadlock on `vkWaitForFences`.
* **Semaphore indexing:** If you encounter validation warnings about `renderFinishedSemaphores` still being in use during presentation, index `renderFinishedSemaphores` by `imageIndex` (matching swapchain image count) rather than `currentFrame`.
* **Shutdown safety:** Always call `vkDeviceWaitIdle(device)` right after exiting the `while` loop so you don't destroy buffers, semaphores, or pipelines while the GPU is still reading them.

For further implementation details, refer to the [Vulkan Guide Mainloop Documentation](https://vkguide.dev "Vulkan Guide rendering loop") or the official [Khronos Vulkan Tutorial on Concurrent Frames](https://vulkan.org "Khronos Vulkan tutorial managing concurrent frames").
