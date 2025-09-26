#ifndef XML_STREAM_ITERATOR_HPP
#define XML_STREAM_ITERATOR_HPP

#include "logger.hpp"

#include <QXmlStreamReader>


#define XML_RAISE_ERROR_BASE(itr, str, ...)	do{ (itr).raiseError(str); PRINT_ERR("[XML] near line %u, " str, (itr).line(), ##__VA_ARGS__); }while(false)
#define XML_RAISE_ERROR(str, ...)			do{ XML_RAISE_ERROR_BASE(itr, str, ##__VA_ARGS__); CHECK_BOOL(false); }while(false)

#define XML_ASSERT(cond)			 do{ if (!(cond)) {XML_RAISE_ERROR("unexpected tag '%s' : '%s'", itr.name().toAscii().constData(), itr.value().toAscii().constData()); CHECK_BOOL(false); } }while(false)
#define XML_ASSERT_X(cond, str, ...) do{ if (!(cond)) {XML_RAISE_ERROR(str, ##__VA_ARGS__);} }while(false)
#define XML_WARN(str, ...)			 do{ PRINT_WARN("[XML] near line %u, " str, (itr).line(), ##__VA_ARGS__); }while(false)




namespace FSBANK
{
/******************************************************************************

    XmlStreamIterator
    -----------------

        Qt's XML stream classes are light weight and simple to use, but the reader is quite
        low level. XmlStreamIterator wraps it up so that the desrialization code isn't littered
        checks for whitespace and going through the redundant tags.

*******************************************************************************/

    class XmlStreamIterator
    {
    public:
        typedef enum TYPE
        {
            TYPE_UNKNOWN = 0,
            TYPE_TAG,
            TYPE_TEXT,
            TYPE_BLOCKSTART,
            TYPE_BLOCKEND
        }TYPE;


        XmlStreamIterator(QXmlStreamReader *reader) : mReader(reader) 
        { 
            Q_ASSERT(mReader->readNext() == QXmlStreamReader::StartDocument);
            nextNonWhitespace();
        }

        const QString& name()  const { return mName;  }
        const QString& value() const { return mValue; }
        TYPE           type()  const { return mType;  }
        unsigned int   line()  const { return mReader->lineNumber(); }

        void raiseError(const char *msg)  { mReader->raiseError(msg); mType = TYPE_UNKNOWN; }

        //prefix ++ operator
        TYPE operator++()
        {
            mName.clear();
            mValue.clear();

            if (mType == TYPE_UNKNOWN)
            {
                //the iterator is in an error state!
                Q_ASSERT(false);
                return mType;
            }

            //reset internal values
            mName = mReader->name().toString();
            mType = TYPE_UNKNOWN;

            QXmlStreamReader::TokenType tokenType = mReader->tokenType();

            //expect either start or end element
            if (tokenType == QXmlStreamReader::EndElement)
            {
                //do nothing
                nextNonWhitespace();
                return mType = TYPE_BLOCKEND;
            }
            else if (tokenType != QXmlStreamReader::StartElement)
            {
                XML_RAISE_ERROR_BASE(*this, "Expected either start or end block");
                raiseError("");
                return mType;
            }

            nextNonWhitespace();
            tokenType = mReader->tokenType();

            //block start  (e.g. <soundbank>)
            if (tokenType == QXmlStreamReader::StartElement)
            {
                mType = TYPE_BLOCKSTART;
            }
            else
            {
                //self closing tag  (e.g. <no_syncpoints/>)
                if (tokenType  == QXmlStreamReader::EndElement)
                {
                    mValue = mName;
                    mType = TYPE_TAG;
                }
                //text element  (e.g. <file>C:\media\dumloop.wav</file>)
                else if (tokenType  == QXmlStreamReader::Characters)
                {
                    //copy before calling readNext()
                    mValue = mReader->text().toString();
                    mType = TYPE_TEXT;
                    mReader->readNext();
                    Q_ASSERT(mReader->tokenType() == QXmlStreamReader::EndElement);
                    Q_ASSERT(mReader->name() == mName);
                }
                else
                {
                    Q_ASSERT(false);
                    raiseError("");
                    return mType;
                }

                nextNonWhitespace();
            }
            return mType;
        }

    private:
        XmlStreamIterator();
        inline void nextNonWhitespace()
        {
            for(;;)
            {
                QXmlStreamReader::TokenType tokenType = mReader->readNext();

                if ( tokenType == QXmlStreamReader::Invalid ||
                     tokenType == QXmlStreamReader::StartElement ||
                     tokenType == QXmlStreamReader::EndElement   ||
                     tokenType == QXmlStreamReader::EndDocument  ||
                     (tokenType == QXmlStreamReader::Characters && !mReader->isWhitespace()) )                       
                {
                    return;
                }
            } 
        }

        QString mName;
        QString mValue;
        TYPE    mType;
        QXmlStreamReader *mReader;
    };
}

#endif //XML_STREAM_ITERATOR_HPP