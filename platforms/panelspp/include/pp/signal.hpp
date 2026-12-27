#ifndef CMS_PP_SIGNAL_HPP
#define CMS_PP_SIGNAL_HPP

/*
 * Events (the observer pattern). A Signal keeps a chain of slots; a slot is a method of one object.
 *
 *     button.clicked.connect(*this, &Counter::increment);
 *
 * Open Watcom cannot take a method as a template argument, so a slot is an object with a virtual
 * function. The plain base classes hold the virtual destructors: with a template base, Watcom can
 * delete a slot without running its destructor.
 */

#include "core.hpp"

namespace pp
{

/** The part of a slot that does not depend on types: its place in the chain. */
class SlotLink : private NonCopyable
{
  public:
    SlotLink() : next(0)
    {
    }
    virtual ~SlotLink()
    {
    }

    SlotLink *next;
};

/** A slot for a method without parameters. */
class Slot : public SlotLink
{
  public:
    virtual void call() = 0;
};

template <class T> class MethodSlot : public Slot
{
  public:
    typedef void (T::*Method)();

    MethodSlot(T &object, Method method) : object_(object), method_(method)
    {
    }
    virtual void call()
    {
        (object_.*method_)();
    }

  private:
    T &object_;
    Method method_;
};

/**
 * Something that happens. The signal owns its slots. The object of a slot must live as long as the
 * signal: in PanelsPP a window owns its widgets, so connecting a widget to its window is safe.
 */
class Signal : private NonCopyable
{
  public:
    Signal() : first_(0), last_(0)
    {
    }
    ~Signal()
    {
        disconnect_all();
    }

    /** Adds a method to call. Returns false when there is no memory. */
    template <class T> bool connect(T &object, void (T::*method)())
    {
        Slot *slot = new MethodSlot<T>(object, method);

        if (slot == 0) {
            return false;
        }
        if (last_ == 0) {
            first_ = slot;
        } else {
            last_->next = slot;
        }
        last_ = slot;
        return true;
    }

    /** Calls every slot, in the order of connection. */
    void emit() const
    {
        for (SlotLink *link = first_; link != 0; link = link->next) {
            static_cast<Slot *>(link)->call();
        }
    }

    bool connected() const
    {
        return first_ != 0;
    }

    void disconnect_all()
    {
        while (first_ != 0) {
            SlotLink *next = first_->next;

            delete first_;
            first_ = next;
        }
        last_ = 0;
    }

  private:
    SlotLink *first_;
    SlotLink *last_;
};

} // namespace pp

#endif
