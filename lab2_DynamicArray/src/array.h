#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <utility>

template <typename T>
class Array final {
 public:
  class Iterator {
   public:
    Iterator(Array* array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    const T& get() const {
      assert(index_ >= 0 && index_ < array_->size());
      return (*array_)[index_];
    }

    void set(const T& value) {
      assert(index_ >= 0 && index_ < array_->size());
      (*array_)[index_] = value;
    }

    void next() { index_ += step_; }

    bool hasNext() const {
      return step_ > 0 ? index_ < array_->size() : index_ >= 0;
    }

   private:
    Array* array_;
    int index_;
    int step_;
  };

  class ConstIterator {
   public:
    ConstIterator(const Array* array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    const T& get() const {
      assert(index_ >= 0 && index_ < array_->size());
      return (*array_)[index_];
    }

    void next() { index_ += step_; }

    bool hasNext() const {
      return step_ > 0 ? index_ < array_->size() : index_ >= 0;
    }

   private:
    const Array* array_;
    int index_;
    int step_;
  };

  Array() : Array(kDefaultCapacity) {}

  explicit Array(int capacity)
      : capacity_(capacity > 0 ? capacity : 0) {
    if (capacity_ > 0) {
      data_ = allocate(capacity_);
    }
  }

  ~Array() { release(); }

  Array(const Array& other) : capacity_(other.capacity_) {
    if (capacity_ > 0) {
      data_ = allocate(capacity_);
      for (int i = 0; i < other.size_; ++i) {
        ::new (static_cast<void*>(data_ + i)) T(other.data_[i]);
      }
      size_ = other.size_;
    }
  }

  Array(Array&& other) noexcept
      : data_(other.data_),
        size_(other.size_),
        capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }

  Array& operator=(const Array& other) {
    if (this != &other) {
      Array copy(other);
      swap(copy);
    }
    return *this;
  }

  Array& operator=(Array&& other) noexcept {
    if (this != &other) {
      release();
      data_ = other.data_;
      size_ = other.size_;
      capacity_ = other.capacity_;
      other.data_ = nullptr;
      other.size_ = 0;
      other.capacity_ = 0;
    }
    return *this;
  }

  int insert(const T& value) { return insert(size_, value); }

  int insert(int index, const T& value) {
    assert(index >= 0 && index <= size_);
    if (size_ == capacity_) {
      grow();
    }

    if (index == size_) {
      ::new (static_cast<void*>(data_ + size_)) T(value);
    } else {
      ::new (static_cast<void*>(data_ + size_)) T(std::move(data_[size_ - 1]));
      for (int i = size_ - 1; i > index; --i) {
        data_[i].~T();
        ::new (static_cast<void*>(data_ + i)) T(std::move(data_[i - 1]));
      }
      data_[index].~T();
      ::new (static_cast<void*>(data_ + index)) T(value);
    }

    ++size_;
    return index;
  }

  void remove(int index) {
    assert(index >= 0 && index < size_);
    for (int i = index; i < size_ - 1; ++i) {
      data_[i].~T();
      ::new (static_cast<void*>(data_ + i)) T(std::move(data_[i + 1]));
    }
    data_[size_ - 1].~T();
    --size_;
  }

  const T& operator[](int index) const {
    assert(index >= 0 && index < size_);
    return data_[index];
  }

  T& operator[](int index) {
    assert(index >= 0 && index < size_);
    return data_[index];
  }

  int size() const { return size_; }

  Iterator iterator() { return Iterator(this, 0, 1); }

  ConstIterator iterator() const { return ConstIterator(this, 0, 1); }

  Iterator reverseIterator() { return Iterator(this, size_ - 1, -1); }

  ConstIterator reverseIterator() const {
    return ConstIterator(this, size_ - 1, -1);
  }

 private:
  static constexpr int kDefaultCapacity = 8;

  static T* allocate(int capacity) {
    T* block = static_cast<T*>(std::malloc(sizeof(T) * static_cast<std::size_t>(capacity)));
    assert(block != nullptr);
    return block;
  }

  void destroy_elements() {
    for (int i = 0; i < size_; ++i) {
      data_[i].~T();
    }
  }

  void release() {
    destroy_elements();
    std::free(data_);
    data_ = nullptr;
    size_ = 0;
    capacity_ = 0;
  }

  void grow() {
    const int new_capacity = capacity_ == 0 ? kDefaultCapacity : capacity_ * 2;
    T* new_data = allocate(new_capacity);
    for (int i = 0; i < size_; ++i) {
      ::new (static_cast<void*>(new_data + i)) T(std::move(data_[i]));
    }
    destroy_elements();
    std::free(data_);
    data_ = new_data;
    capacity_ = new_capacity;
  }

  void swap(Array& other) noexcept {
    T* temp_data = data_;
    data_ = other.data_;
    other.data_ = temp_data;

    int temp_size = size_;
    size_ = other.size_;
    other.size_ = temp_size;

    int temp_capacity = capacity_;
    capacity_ = other.capacity_;
    other.capacity_ = temp_capacity;
  }

  T* data_ = nullptr;
  int size_ = 0;
  int capacity_ = 0;
};
