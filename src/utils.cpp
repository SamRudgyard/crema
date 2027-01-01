#include "utils.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <sstream>

#include "glad/glad.h"
#include "core/console/console.hpp"
#include "core/profiling/profile_method.hpp"

#include "maths/unit_conversions.hpp"

#if defined(__APPLE__)
#include <unistd.h>
#elif defined(__linux__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__EMSCRIPTEN__)
#include <time.h>
#endif

bool doesFileExist(const std::string& filePath)
{
    std::ifstream file(filePath);
    return file.good();
}

const std::string readFile(const std::string& filePath)
{
    CREMA_PROFILE_METHOD();
    if (!doesFileExist(filePath)) Console::get().error("[readFile] File does not exist: '" + filePath + "'");

    // Read the file contents
    std::ifstream file(filePath, std::ios::binary);
    if (!file) Console::get().error("[readFile] File could not be read: '" + std::string(filePath) + "'");

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string contents = buffer.str();

    Console::get().logOnDebug("[readFile] Successfully read file: '" + std::string(filePath) + "'");

    return contents;
}

const std::string getFileExtension(const std::string& filePath) {
    std::string pathStr(filePath);
    size_t dotPos = pathStr.find_last_of('.');
    if (dotPos == std::string::npos || dotPos == pathStr.length() - 1) {
        Console::get().logOnDebug("[getFileExtension] No file extension found in path: '" + filePath + "'");
        return "";
    }
    return pathStr.substr(dotPos);
}

bool isSubstring(const std::string& str, const std::string& substr) {
    return str.find(substr) != std::string::npos;
}

std::vector<std::size_t> getAlphabeticalStringOrder(const std::vector<std::string>& strings)
{
    std::vector<std::size_t> sortedIndices(strings.size());
    for (std::size_t i = 0; i < strings.size(); i++) {
        sortedIndices[i] = i;
    }

    std::sort(sortedIndices.begin(), sortedIndices.end(), [&strings](std::size_t lhs, std::size_t rhs) {
        auto compareCharsCaseInsensitive = [](unsigned char lhsChar, unsigned char rhsChar) {
            return std::tolower(lhsChar) < std::tolower(rhsChar);
        };

        if (std::lexicographical_compare(
                strings[lhs].begin(),
                strings[lhs].end(),
                strings[rhs].begin(),
                strings[rhs].end(),
                compareCharsCaseInsensitive)) {
            return true;
        }

        if (std::lexicographical_compare(
                strings[rhs].begin(),
                strings[rhs].end(),
                strings[lhs].begin(),
                strings[lhs].end(),
                compareCharsCaseInsensitive)) {
            return false;
        }

        return strings[lhs] < strings[rhs];
    });

    return sortedIndices;
}

bool contains(const std::vector<std::string>& vec, const std::string& value) {
    return std::find(vec.begin(), vec.end(), value) != vec.end();
}

void waitTime(double seconds)
{
    if (seconds < 0) return;    // Security check

    // System halt functions
    #if defined(_WIN32)
        Sleep((unsigned long)(seconds*SECONDS_TO_MILLISECONDS));
    #endif
    #if defined(__linux__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__EMSCRIPTEN__)
        struct timespec req = { 0 };
        time_t sec = seconds;
        long nsec = (seconds - sec)*1000000000L;
        req.tv_sec = sec;
        req.tv_nsec = nsec;

        // NOTE: Use nanosleep() on Unix platforms... usleep() it's deprecated
        while (nanosleep(&req, &req) == -1) continue;
    #endif
    #if defined(__APPLE__)
        usleep(seconds*SECONDS_TO_MICROSECONDS);
    #endif
}

double getClockTime()
{
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(now.time_since_epoch()).count();
}

void glCheckError_(const char* file, int line) {
#ifndef NDEBUG
    Console& console = Console::get();
    
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
            case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
            default:                               error = "UNKNOWN_ERROR"; break;
        }
        console.error("[OpenGL] " + error + " at " + std::string(file) + " (line " + std::to_string(line) + ")");
    }

    GLenum framebufferStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (framebufferStatus != GL_FRAMEBUFFER_COMPLETE) {
        std::string error;
        switch (framebufferStatus) {
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:         error = "GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT"; break;
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT: error = "GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT"; break;
            case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:        error = "GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER"; break;
            case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:        error = "GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER"; break;
        }
        console.error("[OpenGL] " + error + " at " + std::string(file) + " (line " + std::to_string(line) + ")");
    }
#endif
}
