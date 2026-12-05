#pragma once
#include <exception>
#include <string>

namespace airport {

    class AirportException : public std::exception {
    protected:
        std::string message_;
    public:
        explicit AirportException(const std::string& m) : message_(m) {}
        const char* what() const noexcept override { return message_.c_str(); }
        virtual ~AirportException() = default;
    };

    class AuthException : public AirportException {
    public: explicit AuthException(const std::string& m) : AirportException("Ошибка авторизации: " + m) {}
    };
    class ValidationException : public AirportException {
    public: explicit ValidationException(const std::string& m) : AirportException("Ошибка валидации: " + m) {}
    };
    class NotFoundException : public AirportException {
    public: explicit NotFoundException(const std::string& m) : AirportException("Не найдено: " + m) {}
    };
    class FileException : public AirportException {
    public: explicit FileException(const std::string& m) : AirportException("Ошибка файла: " + m) {}
    };
    class DuplicateException : public AirportException {
    public: explicit DuplicateException(const std::string& m) : AirportException("Дубликат: " + m) {}
    };

}

