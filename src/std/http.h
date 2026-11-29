/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_HTTP_H
    #define STDLIB_HTTP_H
    #include <algorithm>
    #include <cctype>
    #include <cstddef>
    #include <cstdint>
    #include <cstring>
    #include <cstdio>
    #include <cstdlib>
    #include <functional>
    #include <iostream>
    #include <fstream>
    #include <filesystem>
    #include <random>
    #include <iterator>
    #include <string>
    #include <sstream>
    #ifdef _WIN32
        #include <winsock2.h>
        #include <ws2tcpip.h>
        #include <winhttp.h>
        #include <limits>
        #pragma comment (lib, "Ws2_32.lib")
        #pragma comment (lib, "winhttp.lib")
    #else
        #include <sys/types.h>
        #include <sys/socket.h>
        #include <netinet/in.h>
        #include <arpa/inet.h>
        #include <errno.h>
        #include <netdb.h>
        #include <unistd.h>
        #include <sys/wait.h>
    #endif
    struct HttpModule
    {
    #ifdef _WIN32
        using socket_t = std::uintptr_t;
        static constexpr socket_t invalid_socket = static_cast<socket_t>(~socket_t{0});
        static constexpr int socket_error = -1;
        static int last_socket_error()
        {
            return WSAGetLastError();
        }
    #else
        using socket_t = int;
        static constexpr socket_t invalid_socket = -1;
        static constexpr int socket_error = -1;
        static int last_socket_error()
        {
            return errno;
        }
    #endif
    struct _obn_Request
    {
        std::string _obn_method;
        std::string _obn_path;
        std::string _obn_body;
        std::string _obn_toString() const
        {
            return this->_obn_method + " " + this->_obn_path;
        }
    };
    static std::string _obn_content_type_for_path(const std::string& path)
    {
        const std::size_t query_start = path.find_first_of("?#");
        const std::string clean_path = path.substr(0, query_start);
        const std::size_t extension_start = clean_path.find_last_of('.');
        const std::size_t directory_separator = clean_path.find_last_of("/\\");
        if (extension_start == std::string::npos ||
            (directory_separator != std::string::npos && extension_start < directory_separator))
        {
            return "";
        }
        std::string extension = clean_path.substr(extension_start);
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch)
        {
            return static_cast<char>(std::tolower(ch));
        });
        if (extension == ".html" || extension == ".htm") return "text/html; charset=utf-8";
        if (extension == ".js" || extension == ".mjs" || extension == ".cjs") return "text/javascript; charset=utf-8";
        if (extension == ".css") return "text/css; charset=utf-8";
        if (extension == ".json" || extension == ".map") return "application/json; charset=utf-8";
        if (extension == ".txt") return "text/plain; charset=utf-8";
        if (extension == ".xml") return "application/xml; charset=utf-8";
        if (extension == ".svg") return "image/svg+xml";
        if (extension == ".png") return "image/png";
        if (extension == ".jpg" || extension == ".jpeg") return "image/jpeg";
        if (extension == ".gif") return "image/gif";
        if (extension == ".webp") return "image/webp";
        if (extension == ".ico") return "image/vnd.microsoft.icon";
        if (extension == ".pdf") return "application/pdf";
        if (extension == ".wasm") return "application/wasm";
        if (extension == ".woff") return "font/woff";
        if (extension == ".woff2") return "font/woff2";
        if (extension == ".mp3") return "audio/mpeg";
        if (extension == ".mp4") return "video/mp4";
        return "";
    }
#ifdef _WIN32
    struct _obn_WinHttpHandle
    {
        HINTERNET value;
        explicit _obn_WinHttpHandle(HINTERNET value) : value(value)
        {}
        ~_obn_WinHttpHandle()
        {
            if (this->value)
            {
                WinHttpCloseHandle(this->value);
            }
        }
        _obn_WinHttpHandle(const _obn_WinHttpHandle&) = delete;
        _obn_WinHttpHandle& operator=(const _obn_WinHttpHandle&) = delete;
    };
    inline static bool _obn_toWide(const std::string& value, std::wstring& result)
    {
        if (value.empty())
        {
            result.clear();
            return true;
        }
        const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
        if (length <= 0)
        {
            return false;
        }
        result.resize(static_cast<std::size_t>(length));
        return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(), length) == length;
    }
#else
    inline static std::string _obn_curlConfigValue(const std::string& value)
    {
        std::string escaped = "\"";
        for (const char character : value)
        {
            if (character == '\\' || character == '"')
            {
                escaped.push_back('\\');
            }
            escaped.push_back(character);
        }
        escaped.push_back('"');
        return escaped;
    }
    inline static std::string _obn_shellQuote(const std::string& value)
    {
        std::string quoted = "'";
        for (const char character : value)
        {
            if (character == '\'')
            {
                quoted += "'\\''";
            }
            else
            {
                quoted += character;
            }
        }
        return quoted + "'";
    }
    struct _obn_TemporaryDirectory
    {
        std::filesystem::path path;
        ~_obn_TemporaryDirectory()
        {
            std::error_code error;
            std::filesystem::remove_all(this->path, error);
        }
        _obn_TemporaryDirectory(const _obn_TemporaryDirectory&) = delete;
        _obn_TemporaryDirectory& operator=(const _obn_TemporaryDirectory&) = delete;
        _obn_TemporaryDirectory() : path()
        {}
        std::string _obn_toString() const
        {
            return this->path.string();
        }
    };
#endif
    struct _obn_Response
    {
        socket_t client_socket = invalid_socket;
        std::int32_t _obn_status = 0;
        std::string _obn_body;
        std::string _obn_content_type = "text/html; charset=utf-8";
        std::string _obn_error;
        bool _obn_sent = false;
        std::string _obn_toString() const
        {
            if (!this->_obn_error.empty())
            {
                return this->_obn_error;
            }
            return std::to_string(this->_obn_status) + " " + this->_obn_body;
        }
        void _obn_send()
        {
            if (this->_obn_sent)
            {
                return;
            }
            std::stringstream response_stream;
            const char* reason = "OK";
            switch (this->_obn_status)
            {
                case 201: reason = "Created"; break;
                case 204: reason = "No Content"; break;
                case 400: reason = "Bad Request"; break;
                case 404: reason = "Not Found"; break;
                case 405: reason = "Method Not Allowed"; break;
                case 413: reason = "Payload Too Large"; break;
                case 431: reason = "Request Header Fields Too Large"; break;
                case 500: reason = "Internal Server Error"; break;
                case 501: reason = "Not Implemented"; break;
                default: break;
            }
            response_stream << "HTTP/1.1 " << this->_obn_status << ' ' << reason << "\r\n";
            response_stream << "Content-Type: " << this->_obn_content_type << "\r\n";
            response_stream << "Content-Length: " << this->_obn_body.length() << "\r\n";
            if (this->_obn_status == 405)
            {
                response_stream << "Allow: GET, POST\r\n";
            }
            response_stream << "Connection: close\r\n\r\n" << this->_obn_body;
            const std::string full_packet = response_stream.str();
            std::size_t sent = 0;
            while (sent < full_packet.size())
            {
                #ifdef _WIN32
                    const int bytes_sent = send(this->client_socket, full_packet.data() + sent, static_cast<int>(full_packet.size() - sent), 0);
                #else
                    const ssize_t bytes_sent = send(this->client_socket, full_packet.data() + sent, full_packet.size() - sent, 0);
                #endif
                if (bytes_sent <= 0)
                {
                    break;
                }
                sent += static_cast<std::size_t>(bytes_sent);
            }
            this->_obn_sent = true;
            #ifdef _WIN32
                closesocket(this->client_socket);
            #else
                close(this->client_socket);
            #endif
        }
    };
    inline static _obn_Response _obn_httpRequest(const std::string& method, const std::string& url, const std::string& body, const std::string& headers)
    {
        _obn_Response result;
        if (method.empty() || method.size() > 64 || url.empty() || url.size() > 16384 ||
            headers.size() > 16384 || method.find_first_of("\r\n") != std::string::npos ||
            url.find_first_of("\r\n") != std::string::npos)
        {
            result._obn_error = "HTTP method, URL, or headers are empty, too large, or contain line breaks.";
            return result;
        }
        if (url.find('\0') != std::string::npos || method.find('\0') != std::string::npos ||
            headers.find('\0') != std::string::npos)
        {
            result._obn_error = "HTTP method, URL, and headers cannot contain NUL bytes.";
            return result;
        }
        if (body.size() > 1024 * 1024)
        {
            result._obn_error = "HTTP request body exceeds the 1 MiB limit.";
            return result;
        }
        for (const unsigned char character : method)
        {
            if (!((character >= 'A' && character <= 'Z') ||
                (character >= 'a' && character <= 'z') ||
                (character >= '0' && character <= '9') ||
                std::string("!#$%&'*+-.^_`|~").find(static_cast<char>(character)) != std::string::npos))
            {
                result._obn_error = "HTTP method contains an invalid character.";
                return result;
            }
        }
        for (const unsigned char character : url)
        {
            if (character < 0x20 || character == 0x7F)
            {
                result._obn_error = "HTTP URL contains an invalid control character.";
                return result;
            }
        }
        const std::size_t scheme_end = url.find(':');
        if (scheme_end == std::string::npos || url.compare(scheme_end, 3, "://") != 0 ||
            scheme_end + 3 >= url.size() ||
            url.find_first_of("/?#", scheme_end + 3) == scheme_end + 3)
        {
            result._obn_error = "URL must include a host and use http:// or https://.";
            return result;
        }
        std::string url_scheme = url.substr(0, scheme_end);
        std::transform(url_scheme.begin(), url_scheme.end(), url_scheme.begin(), [](unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        });
        if (url_scheme != "http" && url_scheme != "https")
        {
            result._obn_error = "URL must use http:// or https://.";
            return result;
        }
        #ifdef _WIN32
            std::wstring wide_url;
            std::wstring wide_method;
            if (!_obn_toWide(url, wide_url) || !_obn_toWide(method, wide_method) || body.size() > (std::numeric_limits<DWORD>::max)())
            {
                result._obn_error = "HTTP request contains invalid UTF-8 or is too large.";
                return result;
            }
            URL_COMPONENTS components{};
            components.dwStructSize = sizeof(components);
            components.dwSchemeLength = static_cast<DWORD>(-1);
            components.dwHostNameLength = static_cast<DWORD>(-1);
            components.dwUrlPathLength = static_cast<DWORD>(-1);
            components.dwExtraInfoLength = static_cast<DWORD>(-1);
            if (!WinHttpCrackUrl(wide_url.c_str(), static_cast<DWORD>(wide_url.size()), 0, &components) ||
                (components.nScheme != INTERNET_SCHEME_HTTP && components.nScheme != INTERNET_SCHEME_HTTPS))
            {
                result._obn_error = "URL must use http:// or https://.";
                return result;
            }
            const std::wstring host(components.lpszHostName, components.dwHostNameLength);
            std::wstring path(components.lpszUrlPath, components.dwUrlPathLength);
            if (components.dwExtraInfoLength > 0)
            {
                path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
            }
            if (path.empty())
            {
                path = L"/";
            }
            _obn_WinHttpHandle session(WinHttpOpen(L"Obino HTTP Client/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
            if (!session.value)
            {
                result._obn_error = "Could not initialize WinHTTP.";
                return result;
            }
            WinHttpSetTimeouts(session.value, 5000, 5000, 10000, 15000);
            _obn_WinHttpHandle connection(WinHttpConnect(session.value, host.c_str(), components.nPort, 0));
            if (!connection.value)
            {
                result._obn_error = "Could not connect to the HTTP host.";
                return result;
            }
            const DWORD flags = components.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
            _obn_WinHttpHandle request(WinHttpOpenRequest(connection.value, wide_method.c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
            if (!request.value)
            {
                result._obn_error = "Could not create HTTP request.";
                return result;
            }
            std::size_t header_start = 0;
            while (header_start < headers.size())
            {
                const std::size_t header_end = headers.find('\n', header_start);
                std::string header = headers.substr(header_start, header_end == std::string::npos ? std::string::npos : header_end - header_start);
                if (!header.empty() && header.back() == '\r')
                {
                    header.pop_back();
                }
                if (!header.empty())
                {
                    const std::size_t colon = header.find(':');
                    bool invalid_header = colon == std::string::npos || colon == 0 ||
                        header.find_first_of("\r\n") != std::string::npos;
                    for (const unsigned char character : header)
                    {
                        if ((character < 0x20 && character != '\t') || character == 0x7F)
                        {
                            invalid_header = true;
                        }
                    }
                    if (invalid_header)
                    {
                        result._obn_error = "Invalid HTTP header.";
                        return result;
                    }
                    std::wstring wide_header;
                    if (!_obn_toWide(header, wide_header) || !WinHttpAddRequestHeaders(request.value, wide_header.c_str(), static_cast<DWORD>(wide_header.size()), WINHTTP_ADDREQ_FLAG_ADD))
                    {
                        result._obn_error = "Invalid HTTP header.";
                        return result;
                    }
                }
                if (header_end == std::string::npos)
                {
                    break;
                }
                header_start = header_end + 1;
            }
            const DWORD body_length = static_cast<DWORD>(body.size());
            if (!WinHttpSendRequest(request.value, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                    body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()), body_length, body_length, 0) ||
                !WinHttpReceiveResponse(request.value, nullptr))
            {
                result._obn_error = "HTTP request failed.";
                return result;
            }
            DWORD status_code = 0;
            DWORD status_size = sizeof(status_code);
            if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                    WINHTTP_HEADER_NAME_BY_INDEX, &status_code, &status_size, WINHTTP_NO_HEADER_INDEX))
            {
                result._obn_error = "Could not read HTTP response status.";
                return result;
            }
            result._obn_status = static_cast<std::int32_t>(status_code);
            DWORD available = 0;
            do
            {
                available = 0;
                if (!WinHttpQueryDataAvailable(request.value, &available))
                {
                    result._obn_error = "Could not read HTTP response body.";
                    return result;
                }
                if (available == 0)
                {
                    break;
                }
                if (result._obn_body.size() + available > 8 * 1024 * 1024)
                {
                    result._obn_error = "HTTP response body exceeds the 8 MiB limit.";
                    result._obn_body.clear();
                    result._obn_status = 0;
                    return result;
                }
                const std::size_t old_size = result._obn_body.size();
                result._obn_body.resize(old_size + available);
                DWORD bytes_read = 0;
                if (!WinHttpReadData(request.value, result._obn_body.data() + old_size, available, &bytes_read))
                {
                    result._obn_error = "Could not read HTTP response body.";
                    return result;
                }
                result._obn_body.resize(old_size + bytes_read);
            } while (available > 0);
            return result;
        #else
            if (body.find('\0') != std::string::npos)
            {
                result._obn_error = "HTTP request fields cannot contain NUL bytes.";
                return result;
            }
            std::string curl_config = "silent\nshow-error\nlocation\nmax-time = 15\nmax-filesize = 8388608\n";
            curl_config += "request = " + _obn_curlConfigValue(method) + "\n";
            curl_config += "url = " + _obn_curlConfigValue(url) + "\n";
            std::size_t header_start = 0;
            while (header_start < headers.size())
            {
                const std::size_t header_end = headers.find('\n', header_start);
                std::string header = headers.substr(header_start, header_end == std::string::npos ? std::string::npos : header_end - header_start);
                if (!header.empty() && header.back() == '\r')
                {
                    header.pop_back();
                }
                if (!header.empty())
                {
                    const std::size_t colon = header.find(':');
                    if (colon == std::string::npos || colon == 0 || header.find_first_of("\r\n") != std::string::npos)
                    {
                        result._obn_error = "Invalid HTTP header.";
                        return result;
                    }
                    for (const unsigned char character : header)
                    {
                        if ((character < 0x20 && character != '\t') || character == 0x7F)
                        {
                            result._obn_error = "Invalid HTTP header.";
                            return result;
                        }
                    }
                    curl_config += "header = " + _obn_curlConfigValue(header) + "\n";
                }
                if (header_end == std::string::npos)
                {
                    break;
                }
                header_start = header_end + 1;
            }
            std::error_code filesystem_error;
            const std::filesystem::path temp_root = std::filesystem::temp_directory_path(filesystem_error);
            if (filesystem_error)
            {
                result._obn_error = "Could not locate a temporary directory.";
                return result;
            }
            _obn_TemporaryDirectory temporary;
            std::random_device random;
            for (unsigned attempt = 0; attempt < 8; ++attempt)
            {
                const std::filesystem::path candidate = temp_root / ("obino-http-" + std::to_string(random()) + "-" + std::to_string(random()));
                filesystem_error.clear();
                if (std::filesystem::create_directory(candidate, filesystem_error))
                {
                    temporary.path = candidate;
                    break;
                }
                if (filesystem_error && filesystem_error != std::errc::file_exists)
                {
                    result._obn_error = "Could not create temporary HTTP request files.";
                    return result;
                }
            }
            if (filesystem_error || temporary.path.empty())
            {
                result._obn_error = "Could not create temporary HTTP request files.";
                return result;
            }
            std::filesystem::permissions(temporary.path, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace, filesystem_error);
            if (filesystem_error)
            {
                result._obn_error = "Could not secure temporary HTTP request files.";
                return result;
            }
            const std::filesystem::path config_path = temporary.path / "request.conf";
            const std::filesystem::path body_path = temporary.path / "request.body";
            const std::filesystem::path response_path = temporary.path / "response.body";
            std::ofstream config_file(config_path, std::ios::binary);
            if (!config_file || !(config_file << curl_config))
            {
                result._obn_error = "Could not write HTTP request configuration.";
                return result;
            }
            config_file.close();
            if (!config_file)
            {
                result._obn_error = "Could not finish HTTP request configuration.";
                return result;
            }
            if (!body.empty())
            {
                std::ofstream body_file(body_path, std::ios::binary);
                if (!body_file || !body_file.write(body.data(), static_cast<std::streamsize>(body.size())))
                {
                    result._obn_error = "Could not write HTTP request body.";
                    return result;
                }
                body_file.close();
                if (!body_file)
                {
                    result._obn_error = "Could not finish HTTP request body.";
                    return result;
                }
                std::ofstream append_config(config_path, std::ios::binary | std::ios::app);
                if (!append_config || !(append_config << "data-binary = " << _obn_curlConfigValue("@" + body_path.string()) << "\n"))
                {
                    result._obn_error = "Could not configure HTTP request body.";
                    return result;
                }
            }
            const std::string command = "curl --config " + _obn_shellQuote(config_path.string()) +
                " --output " + _obn_shellQuote(response_path.string()) + " --write-out '%{http_code}' 2>&1";
            std::FILE* pipe = popen(command.c_str(), "r");
            if (!pipe)
            {
                result._obn_error = "Could not start curl. Install curl and ensure it is on PATH.";
                return result;
            }
            char status_buffer[16]{};
            const std::size_t status_bytes = std::fread(status_buffer, 1, sizeof(status_buffer) - 1, pipe);
            const int process_status = pclose(pipe);
            if (process_status == -1 || !WIFEXITED(process_status) || WEXITSTATUS(process_status) != 0)
            {
                result._obn_error = status_bytes > 0
                    ? "HTTP request failed: " + std::string(status_buffer, status_bytes)
                    : "HTTP request failed. Check the URL, network connection, and TLS certificates.";
                return result;
            }
            if (status_bytes != 3 || status_buffer[0] < '0' || status_buffer[0] > '9' ||
                status_buffer[1] < '0' || status_buffer[1] > '9' ||
                status_buffer[2] < '0' || status_buffer[2] > '9')
            {
                result._obn_error = "curl returned an invalid HTTP status.";
                return result;
            }
            result._obn_status = (status_buffer[0] - '0') * 100 + (status_buffer[1] - '0') * 10 + (status_buffer[2] - '0');
            std::ifstream response_file(response_path, std::ios::binary);
            if (!response_file)
            {
                result._obn_error = "Could not read HTTP response body.";
                result._obn_status = 0;
                return result;
            }
            result._obn_body.assign(std::istreambuf_iterator<char>(response_file), std::istreambuf_iterator<char>());
            if (result._obn_body.size() > 8 * 1024 * 1024)
            {
                result._obn_body.clear();
                result._obn_status = 0;
                result._obn_error = "HTTP response body exceeds the 8 MiB limit.";
            }
            return result;
        #endif
    }
    inline static std::string _obn_urlEncode(const std::string& value)
    {
        std::string encoded;
        static constexpr char hex[] = "0123456789ABCDEF";
        for (const unsigned char character : value)
        {
            if ((character >= 'A' && character <= 'Z') ||
                (character >= 'a' && character <= 'z') ||
                (character >= '0' && character <= '9') ||
                character == '-' || character == '_' || character == '.' || character == '~')
            {
                encoded.push_back(static_cast<char>(character));
            }
            else
            {
                encoded.push_back('%');
                encoded.push_back(hex[character >> 4]);
                encoded.push_back(hex[character & 0x0F]);
            }
        }
        return encoded;
    }
    inline static std::string _obn_httpUrl(const std::string& base, const std::string& path)
    {
        std::size_t base_end = base.size();
        while (base_end > 0 && base[base_end - 1] == '/')
        {
            --base_end;
        }
        std::size_t path_start = 0;
        while (path_start < path.size() && path[path_start] == '/')
        {
            ++path_start;
        }
        return base.substr(0, base_end) + "/" + path.substr(path_start);
    }
    class _obn_Listener
    {
        private:
            static constexpr std::size_t MAX_HEADER_SIZE = 16384;
            static constexpr std::size_t MAX_BODY_SIZE = 1024 * 1024;
            std::string ip_address;
            std::uint16_t port;
            socket_t listener_socket = invalid_socket;
            bool winsock_started = false;
            std::function<void(_obn_Request, _obn_Response&)> request_handler;
            static void close_socket(socket_t socket)
            {
                #ifdef _WIN32
                    closesocket(socket);
                #else
                    close(socket);
                #endif
            }
            static std::string lowercase(std::string value)
            {
                std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character)
                {
                    return static_cast<char>(std::tolower(character));
                });
                return value;
            }
            static std::string trim(std::string value)
            {
                const std::size_t first = value.find_first_not_of(" \t");
                if (first == std::string::npos)
                {
                    return "";
                }
                const std::size_t last = value.find_last_not_of(" \t");
                return value.substr(first, last - first + 1);
            }
            bool receive_request(socket_t client, _obn_Request& request, std::int32_t& error_status)
            {
                std::string raw_request;
                std::size_t header_end = std::string::npos;
                char buffer[4096];
                while ((header_end = raw_request.find("\r\n\r\n")) == std::string::npos)
                {
                    if (raw_request.size() >= MAX_HEADER_SIZE)
                    {
                        error_status = 431;
                        return false;
                    }
                    #ifdef _WIN32
                        const int received = recv(client, buffer, sizeof(buffer), 0);
                    #else
                        const ssize_t received = recv(client, buffer, sizeof(buffer), 0);
                    #endif
                    if (received <= 0)
                    {
                        error_status = 400;
                        return false;
                    }
                    raw_request.append(buffer, static_cast<std::size_t>(received));
                }
                if (header_end + 4 > MAX_HEADER_SIZE)
                {
                    error_status = 431;
                    return false;
                }
                const std::size_t request_line_end = raw_request.find("\r\n");
                if (request_line_end == std::string::npos || request_line_end >= header_end)
                {
                    error_status = 400;
                    return false;
                }
                const std::string request_line = raw_request.substr(0, request_line_end);
                const std::size_t first_space = request_line.find(' ');
                const std::size_t second_space = request_line.find(' ', first_space == std::string::npos ? first_space : first_space + 1);
                if (first_space == std::string::npos || second_space == std::string::npos ||
                    first_space == 0 || second_space == first_space + 1 ||
                    (request_line.substr(second_space + 1) != "HTTP/1.0" && request_line.substr(second_space + 1) != "HTTP/1.1"))
                {
                    error_status = 400;
                    return false;
                }
                request._obn_method = request_line.substr(0, first_space);
                request._obn_path = request_line.substr(first_space + 1, second_space - first_space - 1);
                std::size_t content_length = 0;
                bool has_content_length = false;
                std::size_t line_start = request_line_end + 2;
                while (line_start < header_end)
                {
                    const std::size_t line_end = raw_request.find("\r\n", line_start);
                    if (line_end == std::string::npos || line_end > header_end)
                    {
                        error_status = 400;
                        return false;
                    }
                    const std::string line = raw_request.substr(line_start, line_end - line_start);
                    const std::size_t colon = line.find(':');
                    if (colon == std::string::npos || colon == 0)
                    {
                        error_status = 400;
                        return false;
                    }
                    const std::string name = lowercase(trim(line.substr(0, colon)));
                    const std::string value = trim(line.substr(colon + 1));
                    if (name == "content-length")
                    {
                        if (has_content_length || value.empty())
                        {
                            error_status = 400;
                            return false;
                        }
                        for (const char character : value)
                        {
                            if (character < '0' || character > '9')
                            {
                                error_status = 400;
                                return false;
                            }
                            const std::size_t digit = static_cast<std::size_t>(character - '0');
                            if (content_length > (MAX_BODY_SIZE - digit) / 10)
                            {
                                error_status = 413;
                                return false;
                            }
                            content_length = content_length * 10 + digit;
                        }
                        has_content_length = true;
                        if (content_length > MAX_BODY_SIZE)
                        {
                            error_status = 413;
                            return false;
                        }
                    }
                    else if (name == "transfer-encoding" && !value.empty() && lowercase(value) != "identity")
                    {
                        error_status = 501;
                        return false;
                    }
                    line_start = line_end + 2;
                }
                const std::size_t body_start = header_end + 4;
                while (raw_request.size() - body_start < content_length)
                {
                    #ifdef _WIN32
                        const int received = recv(client, buffer, sizeof(buffer), 0);
                    #else
                        const ssize_t received = recv(client, buffer, sizeof(buffer), 0);
                    #endif
                    if (received <= 0)
                    {
                        error_status = 400;
                        return false;
                    }
                    raw_request.append(buffer, static_cast<std::size_t>(received));
                }
                request._obn_body = raw_request.substr(body_start, content_length);
                return true;
            }
            void handle_client(socket_t client)
            {
                _obn_Request request;
                std::int32_t error_status = 400;
                _obn_Response response;
                response.client_socket = client;
                response._obn_status = 200;
                if (!this->receive_request(client, request, error_status))
                {
                    response._obn_status = error_status;
                    response._obn_body = "Invalid or unsupported HTTP request.";
                }
                else if (request._obn_method != "GET" && request._obn_method != "POST")
                {
                    response._obn_status = 405;
                    response._obn_body = "Only GET and POST are supported.";
                }
                else if (this->request_handler)
                {
                    const std::string content_type = _obn_content_type_for_path(request._obn_path);
                    if (!content_type.empty())
                    {
                        response._obn_content_type = content_type;
                    }
                    this->request_handler(std::move(request), response);
                }
                else
                {
                    response._obn_status = 500;
                    response._obn_body = "No request handler is configured.";
                }
                response._obn_send();
            }
        public:
            _obn_Listener(const std::string& ip_address, std::uint16_t port)
            {
                this->ip_address = ip_address;
                this->port = port;
            }
            std::string _obn_toString() const
            {
                return this->ip_address + ":" + std::to_string(this->port);
            }
            ~_obn_Listener()
            {
                if (this->listener_socket != invalid_socket)
                {
                    close_socket(this->listener_socket);
                }
                #ifdef _WIN32
                    if (this->winsock_started)
                    {
                        WSACleanup();
                    }
                #endif
            }
            int listen(std::function<void(_obn_Request, _obn_Response&)> callback)
            {
                this->request_handler = callback;
                int init_status = this->init();
                if (init_status != 0)
                {
                    return init_status;
                }
                return this->run();
            }
            int _obn_listen(std::function<std::string(_obn_Request)> callback)
            {
                if (!callback)
                {
                    return 1;
                }
                return this->listen([callback = std::move(callback)](_obn_Request request, _obn_Response& response)
                {
                    response._obn_body = callback(std::move(request));
                });
            }
            int init()
            {
                #ifdef _WIN32
                    WSADATA wsData;
                    WORD ver = MAKEWORD(2, 2);
                    int wsResult = WSAStartup(ver, &wsData);
                    if (wsResult != 0)
                    {
                        return wsResult;
                    }
                    this->winsock_started = true;
                #endif
                this->listener_socket = socket(AF_INET, SOCK_STREAM, 0);
                if (this->listener_socket == invalid_socket)
                {
                    return last_socket_error();
                }
                sockaddr_in hint{};
                hint.sin_family = AF_INET;
                hint.sin_port = htons(this->port);
                if (inet_pton(AF_INET, this->ip_address.c_str(), &hint.sin_addr) != 1)
                {
                    return last_socket_error();
                }
                int reuse = 1;
                setsockopt(this->listener_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));
                if (bind(this->listener_socket, (struct sockaddr *)&hint, sizeof(hint)) == socket_error)
                {
                    const int error = last_socket_error();
                    close_socket(this->listener_socket);
                    this->listener_socket = invalid_socket;
                    return error;
                }
                if (::listen(this->listener_socket, SOMAXCONN) == socket_error)
                {
                    const int error = last_socket_error();
                    close_socket(this->listener_socket);
                    this->listener_socket = invalid_socket;
                    return error;
                }
                return 0;
            }
            int run()
            {
                while (true)
                {
                    sockaddr_in client_hint{};
                    #ifdef _WIN32
                        int client_size = sizeof(client_hint);
                    #else
                        socklen_t client_size = sizeof(client_hint);
                    #endif
                    const socket_t client = accept(this->listener_socket, (struct sockaddr*)&client_hint, &client_size);
                    if (client == invalid_socket)
                    {
                        return last_socket_error();
                    }
                    this->handle_client(client);
                }
            }
    };
    } inline constexpr _obn_http{};
    using _obn_Request = HttpModule::_obn_Request;
    using _obn_Response = HttpModule::_obn_Response;
    using _obn_Listener = HttpModule::_obn_Listener;
#endif