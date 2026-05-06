#ifndef UTILITY_HPP
#define UTILITY_HPP

#include<type_traits>
#include<random>
#include<QtTypes>

template<bool B, typename T = void>
using enable_if_t = typename std::enable_if<B, T>::type; //where

template<typename Base, typename Derived>
inline constexpr bool is_base_of_v = std::is_base_of<Base, Derived>::value;

qint64 random_int(qint64 min_in, qint64 max_in)
{
    static auto generator = std::random_device{};
    auto distribution = std::uniform_int_distribution(min_in, max_in);
    return distribution(generator);
}

template<typename T>
struct ref_ptr
{
private:
    T* _ptr;
protected:

public:

    ref_ptr() : _ptr()
    {

    }

    ref_ptr(T& t)
    {
        _ptr = &t;
    }

    T& ref()
    {
        if (_ptr != nullptr)
            return *_ptr;
        else throw std::bad_exception();
    }

    void set(T& t)
    {
        _ptr = &t;
    }

    bool isValid()
    {
        return _ptr != nullptr;
    }
    //TODO
};

#endif // UTILITY_HPP
