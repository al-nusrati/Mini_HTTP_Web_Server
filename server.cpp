#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <thread>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>

using namespace std;

const string STUDENT_ID = "533047";
string docRoot;

// complete
bool sendAll(int s, const char* data, size_t len) {
    while (len > 0) {
        ssize_t n = send(s, data, len, 0);
        if (n <= 0) return false;
        data += n;
        len -= n;
    }
    return true;
}

// headers
void sendHeaders(int s, const string& status, const string& type, long length) {
    string h = "HTTP/1.1 " + status + "\r\n"
               "Content-Type: " + type + "\r\n"
               "Content-Length: " + to_string(length) + "\r\n"
               "Connection: close\r\n"
               "X-Student-ID: " + STUDENT_ID + "\r\n\r\n";
    sendAll(s, h.c_str(), h.size());
}

// errors
void sendError(int s, const string& status) {
    string body = "<html><body><h1>" + status + "</h1></body></html>";
    sendHeaders(s, status, "text/html", body.size());
    sendAll(s, body.c_str(), body.size());
}

void clientThread(int s, string addr) {
    string request;
    char buf[8192];
    // read
    while (request.find("\r\n\r\n") == string::npos) {
        int n = recv(s, buf, sizeof(buf), 0);
        if (n <= 0) { close(s); return; }
        request.append(buf, n);
    }

    // log
    string line = request.substr(0, request.find("\r\n"));
    cout << addr + " " + line + "\n" << flush;

    // parse
    char method[16], path[1024], version[16], extra[16];
    int parts = sscanf(line.c_str(), "%15s %1023s %15s %15s", method, path, version, extra);

    // status
    if (parts != 3 || strncmp(version, "HTTP/", 5) != 0) sendError(s, "400 Bad Request");
    else if (strcmp(method, "GET") != 0)                 sendError(s, "501 Not Implemented");
    else {
        // default
        string file = docRoot + (strcmp(path, "/") == 0 ? "/one.html" : path);
        // length
        struct stat st;
        int fd = -1;
        if (stat(file.c_str(), &st) == 0 && S_ISREG(st.st_mode)) fd = open(file.c_str(), O_RDONLY);

        if (fd < 0) sendError(s, "404 Not Found");
        else {
            // types
            string ext = file.substr(file.rfind('.') + 1);
            string type = (ext == "html") ? "text/html" : (ext == "txt") ? "text/plain" : "application/octet-stream";
            sendHeaders(s, "200 OK", type, st.st_size);
            // send
            ssize_t n;
            while ((n = read(fd, buf, sizeof(buf))) > 0 && sendAll(s, buf, n));
            close(fd);
        }
    }
    // close
    close(s);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <port> <document_root>" << endl;
        return 1;
    }
    docRoot = argv[2];
    // sigpipe
    signal(SIGPIPE, SIG_IGN);

    // socket
    int listenSock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in servAddr{};
    servAddr.sin_family      = AF_INET;
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servAddr.sin_port        = htons(atoi(argv[1]));

    // bind
    if (bind(listenSock, (sockaddr*)&servAddr, sizeof(servAddr)) < 0 || listen(listenSock, SOMAXCONN) < 0) {
        perror("bind/listen failed");
        return 1;
    }
    cout << "HTTP server listening on port " << argv[1] << ", serving " << docRoot << endl;

    // threads
    while (true) {
        sockaddr_in cliAddr;
        socklen_t cliLen = sizeof(cliAddr);
        int s = accept(listenSock, (sockaddr*)&cliAddr, &cliLen);
        if (s < 0) continue;
        string addr = string(inet_ntoa(cliAddr.sin_addr)) + ":" + to_string(ntohs(cliAddr.sin_port));
        thread(clientThread, s, addr).detach();
    }
}
