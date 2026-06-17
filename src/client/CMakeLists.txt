#定义SRC_LIST变量，包含所有客户端源文件
aux_source_directory(. SRC_LIST)
#包含实体类源文件
aux_source_directory(../server/entity ENTITY_LIST)

#添加可执行文件，名称为ChatClient，源文件为SRC_LIST
add_executable(ChatClient ${SRC_LIST} ${ENTITY_LIST})

#链接pthread库，确保多线程功能正常
target_link_libraries(ChatClient pthread)
