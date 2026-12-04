#ifndef MODULE_H
#define MODULE_H
#include"Publisher.h"
#include"Subscriber.h"
namespace QES {


class QESCORE_EXPORT  Module: public Publisher , public Subscriber
{
public:
   explicit Module();
};

}

#endif // MODULE_H
