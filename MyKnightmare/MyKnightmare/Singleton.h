#pragma once

template <typename T>
class Singleton {
public:
    static T* GetInstance() {
        static T instance;
        return &instance;
    }

protected:
    Singleton() = default;

private:
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
};


#define MAKE_SINGLETON(ClassName) \
private: \
    ClassName() = default; \
    friend class Singleton<ClassName>;