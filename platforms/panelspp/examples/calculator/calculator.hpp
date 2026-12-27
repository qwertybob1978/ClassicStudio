#ifndef CMS_PP_EX_CALCULATOR_HPP
#define CMS_PP_EX_CALCULATOR_HPP

/* The model of the calculator: whole numbers, one operation at a time, keys in and a number out. */

namespace calculator
{

class Calculator
{
  public:
    Calculator()
    {
        clear();
    }

    /** The number to show. */
    long display() const
    {
        return fresh_ ? value_ : entry_;
    }

    /**
     * One key: a digit, + - * /, = or C (Enter and c are the same as = and C). Returns false for
     * any other key, which changes nothing. Dividing by zero gives zero, as in the C version.
     */
    bool press(int key)
    {
        if (key == 13) {
            key = '=';
        }
        if (key == 'c') {
            key = 'C';
        }
        if (key >= '0' && key <= '9') {
            if (fresh_) {
                entry_ = 0;
            }
            fresh_ = false;
            if (entry_ < 100000000L) {
                entry_ = entry_ * 10 + (key - '0');
            }
            return true;
        }
        if (key == '+' || key == '-' || key == '*' || key == '/' || key == '=') {
            if (!fresh_ || operation_ == 0) {
                apply();
            }
            fresh_ = true;
            operation_ = key == '=' ? 0 : key;
            entry_ = value_;
            return true;
        }
        if (key == 'C') {
            clear();
            return true;
        }
        return false;
    }

    void clear()
    {
        value_ = 0;
        entry_ = 0;
        operation_ = 0;
        fresh_ = true;
    }

  private:
    void apply()
    {
        switch (operation_) {
            case '+':
                value_ += entry_;
                break;
            case '-':
                value_ -= entry_;
                break;
            case '*':
                value_ *= entry_;
                break;
            case '/':
                value_ = entry_ != 0 ? value_ / entry_ : 0;
                break;
            default:
                value_ = entry_;
                break;
        }
    }

    long value_;
    long entry_;
    int operation_;
    bool fresh_;
};

} // namespace calculator

#endif
