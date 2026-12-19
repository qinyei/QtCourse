#-------------------------------------------------
# 实验4：基于多线程技术的多用户聊天室
# subdirs 工程：server + client
#-------------------------------------------------

TEMPLATE = subdirs

SUBDIRS = server \
          client

# 两个子工程都依赖 shared/chatprotocol.h（只读头文件，不单独编译）
OTHER_FILES += shared/chatprotocol.h
