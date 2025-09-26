#ifndef UTIL_HPP
#define UTIL_HPP




/*
    COMPILE_TIME_ASSERT, used to produce compile errors for assertions which can be
    resolved at compile time. All compile time assertions must be defined inside a
    function because the implmentation uses a switch statement.
    
    In VS2005 this will produce "error C2196: case value '0' already used" when
    'pred' is resolved to zero (false).
*/
#define COMPILE_TIME_ASSERT(pred) switch(0){case 0:case pred:;}
    


namespace FSBANK
{
    template <class Ty>
    struct Singleton
    {
        static Ty& instance()
        {
            static Ty sInstance;
            return sInstance;
        }
    };


    template <typename T_Enum>
    class Flags
    {
    public:
        Flags() : mFlags(0) { } //initialize flags to zero
        Flags(const Flags& other) : mFlags(other.mFlags) { }

        inline void set(const T_Enum flag, bool on) { on ? add(flag) : remove(flag); }
        inline void add(const T_Enum flag)    { mFlags |= flag; }
        inline void remove(const T_Enum flag) { mFlags &= ~flag; }
        inline void toggle(const T_Enum flag) { mFlags ^= flag; }
        inline bool has(const T_Enum flag) const { return (mFlags & flag) != 0; }

        inline void mask(const T_Enum mask) { mFlags &= mask; }

        inline Flags<T_Enum> getInverse(const T_Enum mask) { return ~mFlags; }
        operator T_Enum() { return mFlags; }
    private:
        T_Enum mFlags;
    };




} //FSBANK
#endif //UTIL_HPP