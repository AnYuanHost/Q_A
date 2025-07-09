# EES_Base_Struct

***

命名空间EES_Base_Struct定义如下：

    namespace EES_Base_Struct{
        constexpr unsigned int EESEnvironment       = 0;
        constexpr unsigned int EESSubEES            = 1;
            constexpr unsigned int SubEESSuperIndex         = 0;
            constexpr unsigned int SubEESEle                = 1;
            constexpr unsigned int SubEESMap                = 2;
                constexpr unsigned int SubEESMapSize            = 20;
                constexpr unsigned int SubEESLogin                 = 0;
                constexpr unsigned int SubEESSelect                = 1;
                constexpr unsigned int SubEESLogout                = 2;
                constexpr unsigned int SubEESSort                  = 3;
                constexpr unsigned int SubEESGetInf                = 4;
                constexpr unsigned int SubEESGetSuperIndex         = 5;
                constexpr unsigned int SubEESPutInf                = 6;
                constexpr unsigned int SubEESPutSuperIndex         = 7;
                constexpr unsigned int SubEESReadInf               = 8;
                constexpr unsigned int SubEESReadSuperIndex        = 9;
                constexpr unsigned int NewSubEESAddress            = 10;
                constexpr unsigned int FirstSubEESAddress          = 11;
                constexpr unsigned int ReleaseSubEESAddress        = 12;
                constexpr unsigned int FESubEESAddress             = 13;
                constexpr unsigned int NextSubEESAddress           = 14;
                constexpr unsigned int SubEESRetain                = 15;
                constexpr unsigned int SubEESDefragment            = 16;
                constexpr unsigned int SubEESOutTest               = 17;
                constexpr unsigned int SubEESGetOccupy             = 18;
                constexpr unsigned int SubEESPutOccupy             = 19;
        constexpr unsigned int SISOrder        = 2;
        constexpr unsigned int EESParameter    = 3;
            constexpr unsigned int SISParameter  = 0;
                constexpr unsigned int SISPageSize      = 0;
                constexpr unsigned int SISExpandSize    = 1;
                constexpr unsigned int SISRetainSize    = 2;
                constexpr unsigned int SISNextAddress   = 3;
                constexpr unsigned int SISPageEnd       = 4;
                constexpr unsigned int SISEnd           = 5;
                constexpr unsigned int SISLazySize      = 6;
        constexpr unsigned int EESGetMap        = 4;
            constexpr unsigned int SISMap           = 0;
              constexpr unsigned int SISMapSize      = 20;
                constexpr unsigned int SISTest              = 0;
                constexpr unsigned int SISNext              = 1;
                constexpr unsigned int SISSelect            = 2;
                constexpr unsigned int SISLogin             = 3;
                constexpr unsigned int SISLogout            = 4;
                constexpr unsigned int SISSort              = 5;
                constexpr unsigned int SISGetLeastSI        = 6;
                constexpr unsigned int SISRetain            = 7;
                constexpr unsigned int SISNewAddress        = 8;
                constexpr unsigned int SISFirstAddress      = 9;
                constexpr unsigned int SISSuccessAddress    = 10;
                constexpr unsigned int SISReleaseAddress    = 11;
                constexpr unsigned int SISGetFEAddress      = 12;
                constexpr unsigned int SISDefragment        = 13;
                constexpr unsigned int SISGetSuperIndex     = 14;
                constexpr unsigned int SISGetUInt           = 15;
                constexpr unsigned int SISPutSuperIndex     = 16;
                constexpr unsigned int SISPutUInt           = 17;
                constexpr unsigned int SISRelease           = 18;
                constexpr unsigned int SISFEAddress         = 19;
            constexpr unsigned int EEMap        = 1;
                constexpr unsigned int EEExpand         = 0;
                constexpr unsigned int EEReadElement    = 1;
                constexpr unsigned int EEGetElement     = 2;
                constexpr unsigned int EEPutElement     = 3;
                constexpr unsigned int EERetain         = 4;
                constexpr unsigned int EENewAddress     = 5;
                constexpr unsigned int EEReleaseAddress = 6;
                constexpr unsigned int EENextAddress    = 7;
    }

总元素环境检索器基本结构（EES_Base_Struct）通过命名空间确定对于一个总元素环境检索器元素，应该如何解析其结构并操作其信息。
