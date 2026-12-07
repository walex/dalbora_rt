#include "window_handle.hpp"

#ifdef WINDOWS_PLATFORM

LRESULT CALLBACK window_handle_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        // Cerrar ventana
    case WM_DESTROY:
    {
        PostQuitMessage(0);
        return 0;
    }

    // Teclado presionado
    case WM_KEYDOWN:
    {
        if (wParam == VK_ESCAPE)
        {
            PostQuitMessage(0);
        }

        // Ejemplo: pasar input a tu sistema
        // Input::OnKeyDown((uint32_t)wParam);

        return 0;
    }

    case WM_KEYUP:
    {
        // Input::OnKeyUp((uint32_t)wParam);
        return 0;
    }

    // Mouse
    case WM_MOUSEMOVE:
    {
        //int x = GET_X_LPARAM(lParam);
        //int y = GET_Y_LPARAM(lParam);

        // Input::OnMouseMove(x, y);
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        // Input::OnMouseDown(0);
        return 0;
    }

    case WM_LBUTTONUP:
    {
        // Input::OnMouseUp(0);
        return 0;
    }

    // Resize (muy importante para swapchain en DX12)
    case WM_SIZE:
    {
        //UINT width = LOWORD(lParam);
        //UINT height = HIWORD(lParam);

        if (wParam != SIZE_MINIMIZED)
        {
            // Renderer::OnResize(width, height);
        }

        return 0;
    }

    // Evitar flicker
    case WM_ERASEBKGND:
    {
        return 1;
    }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

RHI_WINDOW* window_handle_create(const RHI_WINDOW_DESC* const desc) {

    ASSERT_PTR(desc);

    // Create a simple window using the Win32 API
    WNDCLASS wc = {};
    wc.lpfnWndProc = window_handle_proc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = "MyWindowClass";
    RegisterClass(&wc);
    HWND hwnd = CreateWindowEx(
        0,
        "MyWindowClass",
        desc->title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, static_cast<int>(desc->width), static_cast<int>(desc->height),
        nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );
    if (!hwnd) {
        throw std::exception("Failed to create window");
    }

    RHI_WINDOW* result = new RHI_WINDOW();
    ASSERT_PTR(result);
    result->handle = hwnd;
    result->callbacks = desc->callbacks;
    result->width = desc->width;
    result->height = desc->height;
    return result;
}

void window_handle_destroy(RHI_WINDOW* const window) {
	ASSERT_PTR(window);
	HWND hwnd = static_cast<HWND>(window->handle);
	DestroyWindow(hwnd);
}

static std::atomic<bool> window_running;

void window_handle_main_loop(RHI_WINDOW* const window, int timeout_secs) {

    ASSERT_PTR(window);
    ASSERT_PTR(window->callbacks);

    auto wnd_handle = static_cast<HWND>(window->handle);
    ShowWindow(wnd_handle, SW_SHOW);

    MSG msg = {};

    window_running.store(true);
    window->callbacks->on_init(window);
	std::chrono::steady_clock::time_point start_time = std::chrono::steady_clock::now();
    while (window_running.load() == true)
    {
        // Procesar todos los mensajes pendientes
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                window_running.store(false);
                break;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        
		if (timeout_secs >= 0) {
			auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - start_time).count();
			if (elapsed >= timeout_secs) {
                timeout_secs = -1;
				::SendMessageA(wnd_handle, WM_CLOSE, 0, 0);
			}
		}
    
        if (!window_running.load())
            break;

        window->callbacks->on_idle(window);
    }
    window->callbacks->on_end(window);
}

#endif