#include <stdint.h>
#include <windows.h>

#define internal static
#define local_persist static
#define global_variable static

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;

global_variable bool running;

global_variable BITMAPINFO bitmapInfo;
global_variable void *bitmapMemory;
global_variable int bitmapWidth;
global_variable int bitmapHeight;
global_variable int bytesPerPixel = 4;

internal void drawGradient(int xOffset, int yOffset) {
  int width = bitmapWidth;
  int height = bitmapHeight;

  int pitch = width * bytesPerPixel;
  uint8 *row = static_cast<uint8 *>(bitmapMemory);
  for (int y = 0; y < bitmapHeight; y++) {
    uint8 *pixel = static_cast<uint8 *>(row);
    for (int x = 0; x < bitmapWidth; x++) {
      *pixel = static_cast<uint8>(x + xOffset);
      ++pixel;

      *pixel = static_cast<uint8>(y + yOffset);
      ++pixel;

      *pixel = 0;
      ++pixel;

      *pixel = 0;
      ++pixel;
    }
    row += pitch;
  }
}

internal void win32ResizeDIBSection(int width, int height) {
  if (bitmapMemory) {
    VirtualFree(bitmapMemory, 0, MEM_RELEASE);
  }

  bitmapWidth = width;
  bitmapHeight = height;
  bitmapInfo.bmiHeader.biSize = sizeof(bitmapInfo.bmiHeader);
  bitmapInfo.bmiHeader.biWidth = bitmapWidth;
  bitmapInfo.bmiHeader.biHeight = -bitmapHeight;
  bitmapInfo.bmiHeader.biPlanes = 1;
  bitmapInfo.bmiHeader.biBitCount = 32;
  bitmapInfo.bmiHeader.biCompression = BI_RGB;
  bitmapInfo.bmiHeader.biSizeImage = 0;
  bitmapInfo.bmiHeader.biXPelsPerMeter = 0;
  bitmapInfo.bmiHeader.biYPelsPerMeter = 0;
  bitmapInfo.bmiHeader.biClrUsed = 0;
  bitmapInfo.bmiHeader.biClrImportant = 0;

  int bitmapMemorySize = (bitmapWidth * bitmapHeight) * bytesPerPixel;
  bitmapMemory = VirtualAlloc(0, bitmapMemorySize, MEM_COMMIT, PAGE_READWRITE);
  int pitch = width * bytesPerPixel;

  //  TODO clear to blak;
}

internal void win32UpdateWindow(HDC deviceContext, RECT *clientRect, int x,
                                int y, int width, int height) {

  int windowWidth = clientRect->right - clientRect->left;
  int windowHeight = clientRect->bottom - clientRect->top;
  StretchDIBits(deviceContext, 0, 0, bitmapWidth, bitmapHeight, 0, 0,
                windowWidth, windowHeight, bitmapMemory, &bitmapInfo,
                DIB_RGB_COLORS, SRCCOPY);
}

LRESULT CALLBACK win32WindowCallback(HWND window, UINT message, WPARAM wParam,
                                     LPARAM lParam) {
  LRESULT result = 0;
  switch (message) {
  case WM_SIZE: {
    RECT clientRect;
    GetClientRect(window, &clientRect);
    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;
    win32ResizeDIBSection(width, height);
    OutputDebugStringA("WM_SIZE\n");
  } break;
  case WM_DESTROY: {
    // TODO handle as error
    running = false;
    OutputDebugStringA("WM_DESTROY\n");
  } break;
  case WM_CLOSE: {
    // TODO send error message to user
    running = false;
    PostQuitMessage(0);
    OutputDebugStringA("WM_CLOSE\n");
  } break;
  case WM_ACTIVATEAPP: {
    OutputDebugStringA("WM_ACTIVATEAPP\n");
  } break;
  case WM_PAINT: {
    PAINTSTRUCT paint = {};
    HDC deviceContext = BeginPaint(window, &paint);
    int x = paint.rcPaint.left;
    int y = paint.rcPaint.top;
    int width = paint.rcPaint.right - paint.rcPaint.left;
    int height = paint.rcPaint.bottom - paint.rcPaint.top;
    win32UpdateWindow(deviceContext, &paint.rcPaint, x, y, width, height);
    EndPaint(window, &paint);

  } break;
  default: {
    // OutputDebugStringA("default\n");
    result = DefWindowProcA(window, message, wParam, lParam);
  }
  }
  return result;
}

int CALLBACK WinMain(HINSTANCE instance, HINSTANCE prevInstance, PSTR cmdline,
                     int cmdshow) {

  WNDCLASS windowClass = {};
  windowClass.lpfnWndProc = win32WindowCallback;
  windowClass.hInstance = instance;
  // windowClass.hIcon;
  windowClass.lpszClassName = "handmade hero window";
  if (RegisterClass(&windowClass)) {

    HWND window = CreateWindowEx(0, windowClass.lpszClassName, "handmade :)",
                                 WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                 CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                 CW_USEDEFAULT, 0, 0, instance, 0);

    int xOffset = 0;
    int yOffset = 0;
    if (window) {
      running = true;
      while (running) {

        MSG message;
        while (PeekMessage(&message, 0, 0, 0, PM_REMOVE)) {
          if (message.message == WM_QUIT) {
            running = false;
          }
          TranslateMessage(&message);
          DispatchMessage(&message);
        }
        drawGradient(xOffset, yOffset);
        HDC deviceContext = GetDC(window);
        RECT clientRect;
        GetClientRect(window, &clientRect);
        int windowWidth = clientRect.right - clientRect.left;
        int windowHeight = clientRect.bottom - clientRect.top;
        win32UpdateWindow(deviceContext, &clientRect, 0, 0, windowWidth,
                          windowHeight);
        ReleaseDC(window, deviceContext);
        ++xOffset;
      }
    } else {
      // TODO log stuff
    }

  } else {
    // TODO log stuff
  }

  return 0;
}
