/*****************************************************************************/
/*
*  @file    shPoolAllocator.h
*  @author  MarcoEsparza <maeafinn14@gmail.com>
*  @date    2026/06/27
*  @brief   Fixed-size memory pool allocator.
*
*  Fixed-size memory pool allocator.
*
*  @bug     No bug known.
*/
/*****************************************************************************/
#pragma once

/*****************************************************************************/
/*
*  Includes
*/
/*****************************************************************************/
#include "shPrerequisitesUtilities.h"

namespace shEngineSDK {
/**
*  @brief Fixed-size memory pool allocator.
*/
template <typename T>
class SH_UTILITY_EXPORT PoolAllocator
{
 private:
  /**
  *  @brief Internal structure representing a block in the memory pool.
  */
  struct PoolBlock
  {
    /**
    *  @brief Pointer to the next block in the free list.
    */
    PoolBlock* next = nullptr;
  };

 public:
  using value_type = T;
  using pointer = T*;
  using const_pointer = const T*;
  using reference = T&;
  using const_reference = const T&;
  using size_type = SIZE_T;
  using difference_type = std::ptrdiff_t;

  /**
  *  @brief Rebind structure to allow the allocator to be used with different types.
  */
  template <typename U>
  struct rebind
  {
    /**
    *  @brief Type of the allocator rebound to type U.
    */
    using other = PoolAllocator<U>;
  };

  /**
  *  @brief Constructor for the PoolAllocator.
  * 
  *  @param size_type blockSize: The size of each block in the memory pool
  *                              (default is sizeof(T)).
  *  @param size_type numBlocks: The number of blocks in the memory pool (default is 64).
  */
  explicit PoolAllocator(size_type blockSize = sizeof(T), size_type numBlocks = 64)
    : m_blockSize(alignBlockSize(blockSize)),
      m_numBlocks(numBlocks)
  {
    if (m_numBlocks == 0)
    {
      m_numBlocks = 1;
    }

    m_buffer = static_cast<Byte*>(::operator new(m_blockSize * m_numBlocks,
               std::align_val_t(alignof(T))));
    buildFreeList();
  }

  /**
  *  @brief Copy constructor for the PoolAllocator.
  * 
  *  @param const PoolAllocator<U>& other: The other PoolAllocator to copy from.
  */
  template <typename U>
  PoolAllocator(const PoolAllocator<U>& other) noexcept
    : m_blocksPerChunk(other.blockCapacity())
  {}

  /**
  *  @brief Move constructor for the PoolAllocator.
  */
  PoolAllocator(PoolAllocator&& other) noexcept
  {
    moveFrom(other);
  }

  /**
  *  @brief Destructor for the PoolAllocator. Releases the allocated memory.
  */
  ~PoolAllocator()
  {
    release();
  }

  /***************************************************************************/
  /*
  *  Operators
  */
  /***************************************************************************/
 public:
  /**
  *  @brief Deleted copy assignment operator for the PoolAllocator.
  */
  PoolAllocator(const PoolAllocator&) = delete;
  PoolAllocator&
  operator=(const PoolAllocator&) = delete;

  /**
  *  @brief Move assignment operator for the PoolAllocator.
  * 
  *  @param PoolAllocator&& other: The other PoolAllocator to move from.
  * 
  *  @return PoolAllocator&: Reference to the current PoolAllocator after the move.
  */
  PoolAllocator&
  operator=(PoolAllocator&& other) noexcept
  {
    if (this != &other)
    {
      release();
      moveFrom(other);
    }

    return *this;
  }

  /***************************************************************************/
  /*
  *  Functions
  */
  /***************************************************************************/
 public:
  /**
  *  @brief Allocates a block of memory from the pool.
  * 
  *  @param size_type n: The number of blocks to allocate (default is 1).
  * 
  *  @return pointer: Pointer to the allocated block of memory.
  */
  pointer
  allocate(size_type n = 1)
  {
    if (n != 1 || m_freeHead == nullptr)
    {
      throw std::bad_alloc{};
    }

    PoolBlock* block = m_freeHead;
    m_freeHead = m_freeHead->next;

    ++m_allocs;
    ++m_current;
    m_peak = std::max(m_peak, m_current);

    return reinterpret_cast<pointer>(block);
  }

  /**
  *  @brief Deallocates a block of memory and returns it to the pool.
  * 
  *  @param pointer p: Pointer to the block of memory to deallocate.
  *  @param size_type n: The number of blocks to deallocate (default is 1).
  */
  void
  deallocate(pointer p, size_type n = 1) noexcept
  {
    if (p == nullptr || n != 1)
    {
      return;
    }

    auto* block = reinterpret_cast<PoolBlock*>(p);
    block->next = m_freeHead;
    m_freeHead = block;

    ++m_frees;
    if (m_current > 0)
    {
      --m_current;
    }
  }

  /**
  *  @brief Constructs an object of type T in the allocated memory block.
  * 
  *  @param Args&&... args: Arguments to forward to the constructor of T.
  */
  template <typename... Args>
  pointer
  construct(Args&&... args)
  {
    pointer p = allocate(1);
    ::new (static_cast<void*>(p)) T(std::forward<Args>(args)...);
    return p;
  }

  /**
  *  @brief Destroys an object of type T and deallocates the memory block.
  * 
  *  @param pointer p: Pointer to the object to destroy.
  */
  void
  destroy(pointer p) noexcept
  {
    if (p == nullptr)
    {
      return;
    }

    p->~T();
    deallocate(p);
  }

  /**
  *  @brief Returns the size of each block in the memory pool.
  */
  size_type
  blockSize() const noexcept { return m_blockSize; }

  /**
  *  @brief Returns the number of blocks in the memory pool.
  */
  size_type
  numBlocks() const noexcept { return m_numBlocks; }

  /**
  *  @brief Returns the total number of allocations made from the pool.
  */
  size_type
  allocs() const noexcept { return m_allocs; }

  /**
  *  @brief Returns the total number of deallocations made to the pool.
  */
  size_type
  frees() const noexcept { return m_frees; }

  /**
  *  @brief Returns the current number of allocated blocks in the pool.
  */
  size_type
  current() const noexcept { return m_current; }

  /**
  *  @brief Returns the peak number of allocated blocks in the pool.
  */
  size_type
  peak() const noexcept { return m_peak; }

  /**
  *  @brief Returns a pointer to the underlying buffer of the memory pool.
  */
  void*
  buffer() const noexcept { return m_buffer; }

  /**
  *  @brief Returns a pointer to the head of the free list in the memory pool.
  */
  PoolBlock*
  freeHead() const noexcept { return m_freeHead; }

 private:
  /**
  *  @brief Aligns the block size to the alignment requirements of type T.
  * 
  *  @param size_type blockSize: The original block size.
  * 
  *  @return size_type: The aligned block size.
  */
  static size_type
  alignBlockSize(size_type blockSize) noexcept
  {
    const size_type minSize = std::max(sizeof(T), sizeof(PoolBlock));
    blockSize = std::max(blockSize, minSize);

    const size_type alignment = alignof(T);
    return (blockSize + (alignment - 1)) & ~(alignment - 1);
  }

  /**
  *  @brief Builds the free list of blocks in the memory pool.
  */
  void
  buildFreeList() noexcept
  {
    m_freeHead = nullptr;

    for (size_type i = 0; i < m_numBlocks; ++i)
    {
      auto* block = reinterpret_cast<PoolBlock*>(m_buffer + (i * m_blockSize));
      block->next = m_freeHead;
      m_freeHead = block;
    }
  }

  /**
  *  @brief Moves the state from another PoolAllocator to this one.
  * 
  *  @param PoolAllocator& other: The other PoolAllocator to move from.
  */
  void
  moveFrom(PoolAllocator& other) noexcept
  {
    m_blockSize = other.m_blockSize;
    m_numBlocks = other.m_numBlocks;
    m_buffer = other.m_buffer;
    m_allocs = other.m_allocs;
    m_frees = other.m_frees;
    m_current = other.m_current;
    m_peak = other.m_peak;
    m_freeHead = other.m_freeHead;

    other.m_blockSize = 0;
    other.m_numBlocks = 0;
    other.m_buffer = nullptr;
    other.m_allocs = 0;
    other.m_frees = 0;
    other.m_current = 0;
    other.m_peak = 0;
    other.m_freeHead = nullptr;
  }

  /**
  *  @brief Releases the allocated memory and resets the state of the PoolAllocator.
  */
  void
  release() noexcept
  {
    if (m_buffer != nullptr)
    {
      ::operator delete(m_buffer, std::align_val_t(alignof(T)));
      m_buffer = nullptr;
    }

    m_freeHead = nullptr;
    m_blockSize = 0;
    m_numBlocks = 0;
    m_allocs = 0;
    m_frees = 0;
    m_current = 0;
    m_peak = 0;
  }

 private:
  /**
  *  @brief Size of each block in the memory pool.
  */
  size_type m_blockSize = 0;

  /**
  *  @brief Number of blocks in the memory pool.
  */
  size_type m_numBlocks = 0;

  /**
  *  @brief Pointer to the underlying buffer of the memory pool.
  */
  Byte* m_buffer = nullptr;

  /**
  *  @brief Statistics for tracking allocations and deallocations.
  */
  size_type m_allocs = 0;

  /**
  *  @brief Statistics for tracking deallocations.
  */
  size_type m_frees = 0;

  /**
  *  @brief Current number of allocated blocks in the pool.
  */
  size_type m_current = 0;

  /**
  *  @brief Peak number of allocated blocks in the pool.
  */
  size_type m_peak = 0;

  /**
  *  @brief Pointer to the head of the free list in the memory pool.
  */
  PoolBlock* m_freeHead = nullptr;
};
}
