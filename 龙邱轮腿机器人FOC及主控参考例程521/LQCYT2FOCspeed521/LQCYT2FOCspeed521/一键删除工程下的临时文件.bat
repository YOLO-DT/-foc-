 
rmdir /Q /S settings
for %%c in (cm0plus cm0plus_cm4 cm4_mc) do (
        rmdir /Q /S  %%c\rev_a
        rmdir /Q /S  %%c\release
        rmdir /Q /S  %%c\debug        
        rmdir /Q /S  %%c\settings
        rmdir /Q /S  %%c\libcrypto\Obj
        rmdir /Q /S  %%c\libcrypto\settings
        del   /Q     %%c\BuildLog.log
        del   /Q     %%c\*.dep
        del   /Q     %%c\libcrypto\BuildLog.log        
)
#最新更新龙邱科技26.3.21

