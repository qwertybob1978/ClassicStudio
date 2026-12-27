#ifndef CMS_PP_LIST_HPP
#define CMS_PP_LIST_HPP

/* A list with a fixed capacity, for values that can be copied. */

namespace pp
{

/** At most Capacity items. add() says when the list is full; at() is safe for any index. */
template <class T, int Capacity> class List
{
  public:
    List() : count_(0)
    {
    }

    int size() const
    {
        return count_;
    }
    int capacity() const
    {
        return Capacity;
    }
    bool full() const
    {
        return count_ == Capacity;
    }

    bool add(const T &item)
    {
        if (full()) {
            return false;
        }
        items_[count_++] = item;
        return true;
    }
    bool remove_at(int index)
    {
        if (index < 0 || index >= count_) {
            return false;
        }
        for (--count_; index < count_; ++index) {
            items_[index] = items_[index + 1];
        }
        return true;
    }
    void clear()
    {
        count_ = 0;
    }

    /** The item at index, or an empty item for an index outside the list. */
    const T &at(int index) const
    {
        return index >= 0 && index < count_ ? items_[index] : none_;
    }

  private:
    T items_[Capacity];
    T none_;
    int count_;
};

} // namespace pp

#endif
