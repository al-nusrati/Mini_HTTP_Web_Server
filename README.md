# Mini HTTP/1.1 Web Server

A small multi-threaded HTTP/1.1 web server written in C++ on Linux using Berkeley (BSD) sockets.
It serves static files from a document root folder to curl and web browsers.

Built for the Computer Networks Lab Final (Syndicate A).

## Features

- One thread per connection (`std::thread` + `detach`)
- Reads the request with `recv()` in a loop until `\r\n\r\n`
- Logs every request as `IP:port request-line`
- Status codes: `200 OK`, `400 Bad Request`, `404 Not Found`, `501 Not Implemented`
- Headers: `Content-Type`, `Content-Length`, `Connection: close`, `X-Student-ID`
- Content types: `.html` → `text/html`, `.txt` → `text/plain`, anything else → `application/octet-stream`
- Sends the complete file even when `send()` is partial
- `/` serves `/one.html`
- Ignores `SIGPIPE`, sets `SO_REUSEADDR`
- No HTTP libraries: only standard C++ and POSIX / BSD sockets

## Build and run (Linux / WSL)

```bash
g++ -Wall -o server server.cpp -pthread
./server 43047 ./my_web/
```

Then open `http://localhost:43047/one.html` in a browser.

## Tests

```bash
printf 'GET /one.html HTTP/1.1\r\nHost: localhost\r\n\r\n' | nc -q 2 localhost 43047
curl -v http://localhost:43047/              # 200, one.html
curl -v http://localhost:43047/three.html    # 200, text/html
curl -v -o /dev/null http://localhost:43047/big.txt   # 200, text/plain
curl -v http://localhost:43047/five.html     # 404
curl -v -X POST http://localhost:43047/      # 501
printf 'GET /one.html\r\n\r\n' | nc -q 2 localhost 43047   # 400

curl -s -o copy.txt http://localhost:43047/big.txt
cmp copy.txt my_web/big.txt && echo IDENTICAL

for i in 1 2 3 4 5; do curl -s -o /dev/null -w "%{http_code}\n" http://localhost:43047/big.txt & done; wait
```

## Files

| File | Description |
|---|---|
| `server.cpp` | The server |
| `my_web/` | Document root (one.html, two.html, three.html, four.html, big.txt) |
| `Lab-Final.docx` | Lab report with test screenshots |
| `viva_guide.html` | Full explanation of the code and tests |
