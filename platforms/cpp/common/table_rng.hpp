#ifndef CMS_CPP_TABLE_RNG_HPP
#define CMS_CPP_TABLE_RNG_HPP

/* The seeded generator of the table games: a 32-bit linear congruential generator, masked so that
 * every platform (also one with a 64-bit long) draws the same numbers from the same seed. It gives
 * the sequence of table_rng.h of the C games. No constructor: call seed() first. */

namespace table
{

class Rng
{
  public:
    void seed(unsigned long value)
    {
        state_ = (value * 2654435761UL + 12345UL) & 0xFFFFFFFFUL;
    }
    /** A number from 0 to limit - 1 (limit at most 32767). */
    unsigned below(unsigned limit)
    {
        state_ = (state_ * 1103515245UL + 12345UL) & 0xFFFFFFFFUL;
        return limit ? (unsigned)(((state_ >> 16) & 0x7FFFUL) % limit) : 0;
    }

  private:
    unsigned long state_;
};

} // namespace table

#endif
