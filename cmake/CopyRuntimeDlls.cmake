# Copies the runtime DLLs listed in DLLS into DEST. Does nothing when the list is empty.
# Invoked from a POST_BUILD step: cmake -DDLLS="a.dll;b.dll" -DDEST=dir -P CopyRuntimeDlls.cmake
if(NOT DLLS)
    return()
endif()
foreach(dll IN LISTS DLLS)
    if(EXISTS "${dll}")
        file(COPY "${dll}" DESTINATION "${DEST}")
    endif()
endforeach()
