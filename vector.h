#pragma once
#include <cstdlib>
#include <cstring>
#include <memory>
#include <type_traits>
#include <utility>
#include <initializer_list>

template<typename T>
class fast_vector {
private:
    T* data_;
    size_t size_;
    size_t capacity_;

    // Allocate aligned memory for better performance
    T* allocate(size_t n) {
        if (n == 0) return nullptr;
        if constexpr (alignof(T) > alignof(std::max_align_t)) {
            return static_cast<T*>(std::aligned_alloc(alignof(T), n * sizeof(T)));
        } else {
            return static_cast<T*>(std::malloc(n * sizeof(T)));
        }
    }

    void deallocate(T* p) noexcept {
        std::free(p);
    }

    // Construct elements in place
    void construct_range(T* first, T* last) {
        if constexpr (std::is_trivially_default_constructible_v<T>) {
            std::memset(first, 0, (last - first) * sizeof(T));
        } else {
            for (T* p = first; p != last; ++p) {
                new (p) T();
            }
        }
    }

    void construct_range(T* first, T* last, const T& value) {
        for (T* p = first; p != last; ++p) {
            new (p) T(value);
        }
    }

    template<typename InputIt>
    void construct_range(T* first, T* last, InputIt first2) {
        for (T* p = first; p != last; ++p, ++first2) {
            new (p) T(*first2);
        }
    }

    // Destroy elements
    void destroy_range(T* first, T* last) noexcept {
        if constexpr (!std::is_trivially_destructible_v<T>) {
            for (T* p = first; p != last; ++p) {
                p->~T();
            }
        }
    }

    // Realocate with exponential growth
    void reallocate(size_t new_capacity) {
        T* new_data = allocate(new_capacity);

        // Move existing elements
        if constexpr (std::is_trivially_copyable_v<T>) {
            std::memcpy(new_data, data_, size_ * sizeof(T));
        } else {
            for (size_t i = 0; i < size_; ++i) {
                new (new_data + i) T(std::move(data_[i]));
                data_[i].~T();
            }
        }

        deallocate(data_);
        data_ = new_data;
        capacity_ = new_capacity;
    }

    // Ensure capacity for new elements
    void ensure_capacity(size_t needed) {
        if (needed > capacity_) {
            size_t new_capacity = capacity_ ? capacity_ * 2 : 8;
            while (new_capacity < needed) {
                new_capacity *= 2;
            }
            reallocate(new_capacity);
        }
    }

public:
    // Constructors
    fast_vector() noexcept : data_(nullptr), size_(0), capacity_(0) {}

    explicit fast_vector(size_t n) : data_(nullptr), size_(0), capacity_(0) {
        resize(n);
    }

    fast_vector(size_t n, const T& value) : data_(nullptr), size_(0), capacity_(0) {
        assign(n, value);
    }

    template<typename InputIt>
    fast_vector(InputIt first, InputIt last) : data_(nullptr), size_(0), capacity_(0) {
        assign(first, last);
    }

    fast_vector(const fast_vector& other) : data_(nullptr), size_(0), capacity_(0) {
        if (!other.empty()) {
            data_ = allocate(other.size_);
            capacity_ = other.size_;

            if constexpr (std::is_trivially_copyable_v<T>) {
                std::memcpy(data_, other.data_, other.size_ * sizeof(T));
                size_ = other.size_;
            } else {
                size_ = 0;
                for (size_t i = 0; i < other.size_; ++i) {
                    new (data_ + size_) T(other.data_[i]);
                    ++size_;
                }
            }
        }
    }

    fast_vector(fast_vector&& other) noexcept : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    fast_vector(std::initializer_list<T> init) : data_(nullptr), size_(0), capacity_(0) {
        assign(init.begin(), init.end());
    }

    // Destructor
    ~fast_vector() noexcept {
        clear();
        deallocate(data_);
    }

    // Assignment
    fast_vector& operator=(const fast_vector& other) {
        if (this != &other) {
            fast_vector(other).swap(*this);
        }
        return *this;
    }

    fast_vector& operator=(fast_vector&& other) noexcept {
        if (this != &other) {
            clear();
            deallocate(data_);
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    fast_vector& operator=(std::initializer_list<T> init) {
        assign(init.begin(), init.end());
        return *this;
    }

    template<typename InputIt>
    void assign(InputIt first, InputIt last) {
        clear();
        size_t count = last - first;
        ensure_capacity(count);

        if constexpr (std::is_trivially_copyable_v<T> &&
                      std::is_pointer_v<InputIt> &&
                      std::is_same_v<std::remove_cv_t<std::remove_pointer_t<InputIt>>, T>) {
            std::memcpy(data_, first, count * sizeof(T));
            size_ = count;
        } else {
            for (; first != last; ++first) {
                new (data_ + size_) T(*first);
                ++size_;
            }
        }
    }

    void assign(size_t n, const T& value) {
        clear();
        resize(n, value);
    }

    // Element access
    T& operator[](size_t pos) noexcept {
        return data_[pos];
    }

    const T& operator[](size_t pos) const noexcept {
        return data_[pos];
    }

    T& at(size_t pos) {
        if (pos >= size_) {
            throw std::out_of_range("vector::at");
        }
        return data_[pos];
    }

    const T& at(size_t pos) const {
        if (pos >= size_) {
            throw std::out_of_range("vector::at");
        }
        return data_[pos];
    }

    T& front() noexcept {
        return data_[0];
    }

    const T& front() const noexcept {
        return data_[0];
    }

    T& back() noexcept {
        return data_[size_ - 1];
    }

    const T& back() const noexcept {
        return data_[size_ - 1];
    }

    T* data() noexcept {
        return data_;
    }

    const T* data() const noexcept {
        return data_;
    }

    // Iterators
    T* begin() noexcept {
        return data_;
    }

    const T* begin() const noexcept {
        return data_;
    }

    T* end() noexcept {
        return data_ + size_;
    }

    const T* end() const noexcept {
        return data_ + size_;
    }

    // Capacity
    bool empty() const noexcept {
        return size_ == 0;
    }

    size_t size() const noexcept {
        return size_;
    }

    size_t capacity() const noexcept {
        return capacity_;
    }

    void reserve(size_t new_cap) {
        if (new_cap > capacity_) {
            reallocate(new_cap);
        }
    }

    void shrink_to_fit() {
        if (size_ < capacity_) {
            reallocate(size_);
        }
    }

    // Modifiers
    void clear() noexcept {
        destroy_range(data_, data_ + size_);
        size_ = 0;
    }

    void resize(size_t n) {
        if (n > size_) {
            ensure_capacity(n);
            construct_range(data_ + size_, data_ + n);
            size_ = n;
        } else if (n < size_) {
            destroy_range(data_ + n, data_ + size_);
            size_ = n;
        }
    }

    void resize(size_t n, const T& value) {
        if (n > size_) {
            ensure_capacity(n);
            construct_range(data_ + size_, data_ + n, value);
            size_ = n;
        } else if (n < size_) {
            destroy_range(data_ + n, data_ + size_);
            size_ = n;
        }
    }

    void push_back(const T& value) {
        ensure_capacity(size_ + 1);
        new (data_ + size_) T(value);
        ++size_;
    }

    void push_back(T&& value) {
        ensure_capacity(size_ + 1);
        new (data_ + size_) T(std::move(value));
        ++size_;
    }

    template<typename... Args>
    T& emplace_back(Args&&... args) {
        ensure_capacity(size_ + 1);
        new (data_ + size_) T(std::forward<Args>(args)...);
        return data_[size_++];
    }

    void pop_back() noexcept {
        if (size_ > 0) {
            --size_;
            data_[size_].~T();
        }
    }

    void swap(fast_vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }
};