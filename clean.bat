:: COMPILE ALL
:: for %%f in (dir src\*.cpp) DO cl /I src /EHsc /c  %%f

:: COMPILE INDIVIDUAL .cpp FILES    
::cl /I src /EHsc /c  <file>.cpp 


:: CLEANUP
::for %%f in (dir *.obj) DO del %%f

del /Q build\*.*
del /Q bin\*.* 