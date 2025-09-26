#ifndef _FSBANK_MD5HASH
#define _FSBANK_MD5HASH

namespace FSBANK
{
    class MD5Hash
    {
      private:

        /* Unlike previous versions of this code, uint32 need not be exactly
           32 bits, merely 32 bits or more.  Choosing a data type which is 32
           bits instead of 64 is not important; speed is considerably more
           important.  ANSI guarantees that "unsigned long" will be big enough,
           and always using it seems to have few disadvantages.  */
        typedef unsigned long uint32;

        struct MD5Context
        {
	        uint32 buf[4];
	        uint32 bits[2];
	        unsigned char in[64];
        };

      public:

        MD5Hash();

        void        init();
        void        update(void const *data, unsigned len);
        void        final(unsigned char digest[16]);

      private:

        void        transform(uint32 buf[4], const unsigned char inraw[64]);
        uint32      getu32(const unsigned char *addr);
        void        putu32(uint32 data, unsigned char *addr);

        MD5Context  ctx;
    };
};

#endif  // _FSBANK_MD5HASH
