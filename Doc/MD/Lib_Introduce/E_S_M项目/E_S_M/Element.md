# Element
***
Element（元素）结构体，作为本框架的基本操作单位，一切操作都发生在具体的元素上。其结构定义如下：

    struct Element {
		unsigned int Size;
		char* KeySpace;

		Element();
		Element(unsigned int S, char* keySpace);
		Element(const Element& Ele);
		~Element() noexcept;
		void operator&=(Element& Ele);
		void operator=(const Element& Ele);
		void operator|=(const Element& Ele);
	};

在成员变量上，使用无符号整型成员（Size）表示空间大小，字符指针成员（KeySpace）指向分配的内存空间。这两个成员表示元素在计算机中所占的一段实际空间。
三个构造函数负责在代码编写过程中指导构造元素。无参构造函数和带参构造函数用于快速构造一个元素，深拷贝构造函数则用于快速处理一些特殊情况。
析构函数用于在编写过程中快速通用地释放元素，noexcept关键词用于防止在异常处理过程中的错误释放。
重载&=、=、|=符号用于完成基本的元素信息传递功能。
***
## 无参构造函数

    Element();

该函数无参构造一个空元素，其大小（Size）为0，内存地址（KeySpace）为nullptr。
该函数可以简洁的创建一个空元素，其可以很方便的用于其新的构造函数，虽然这往往意味着其不能快速析构。

    {
        Element UIntElement;
        NewUIntElementFunction(EmptyElement, UIntElement);

        ReleaseElementFunction(EmptyElement, UIntElement);
    }

在上述例子中，创建一个无符号整型元素并构造，因为无符号整型元素是简单元素，所以其可以通过通用的释放函数释放，而该函数希望达成的功能基本等价于析构函数，所以可以省略释放函数，直接在代码块结束时自动调用析构函数进行释放。

    {
        Element FstreamElement;
        NewFstreamFunction(EmptyElement, FstreamElement);

        ReleaseFstreamFunction(EmptyElement, FstreamElement);
    }

在上述例子中，创建一个文件元素并构造，但文件元素并不是简单元素，不应该通过通用的释放函数进行释放，需要专有的释放函数进行处理。此时，必须写上专门的释放函数。
***

