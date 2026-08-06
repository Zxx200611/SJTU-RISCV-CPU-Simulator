#pragma once

#include<Common.hpp>
#include<string>
#include<cctype>
#include<climits>

namespace Simulator
{

inline bool inRange(int l,int r,int i,int circular_size=INT_MAX)
{
    if(l<=r) return l<=i&&i<=r;
    else return (l<=i&&i<circular_size)||(0<=i&&i<=r);
}
inline u32 mask(size_t bit_width)
{
    return bit_width==32 ? ~0u : ((1u<<bit_width)-1u);
}
inline u32 extractInterval(u32 value,size_t l,size_t r)
{
    assert(l<=r&&"extractInterval: invalid interval");
    return (value>>l)&mask(r-l+1);
}
inline u32 signExtend(u32 value,size_t bit_width)
{
    assert(bit_width>0&&bit_width<=32&&"signExtend: Invalid width");
    if(bit_width==32) return value;
    if(value&(1u<<(bit_width-1))) value|=(~0u<<bit_width);
    return value;
}
inline u32 hexToInt(const std::string &s)
{
    u32 res=0;
    assert(s.size()<=32&&"hexToInt: Invalid input length.");
    for(size_t i=0;i<s.size();i++)
    {
        if(isdigit(s[i])) res=16*res+s[i]-'0';
        else if(islower(s[i])&&s[i]<='f') res=16*res+s[i]-'a'+10;
        else if(isupper(s[i])&&s[i]<='F') res=16*res+s[i]-'A'+10;
        else assert(false&&"hexToInt: Invalid char.");
    }
    return res;
}
    
}
