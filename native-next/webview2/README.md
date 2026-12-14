# WebView2 Vue host

The WebView2 host loads the original Vue application from a loopback-only static server. The same Node process starts the full NetEase API and proxies API requests to it, preserving the renderer's same-origin request path.

The native Windows host starts one child Node runtime in a kill-on-close job object. The Vue renderer uses standard browser APIs. Electron is not included.

The Windows workflow builds the Vue renderer, compiles the Win32 WebView2 host, packages the Node API and Vue assets into one NSIS installer, then publishes it to Win64-Next.
