// 024_24: diagnostic-only public CF API interposition; not a complete CF census.
#define _DARWIN_C_SOURCE
#include <CoreFoundation/CoreFoundation.h>
#include <dlfcn.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <inttypes.h>
#ifdef CONTROL
static int calls[2];
static int observer1,observer2;
static void cb(CFNotificationCenterRef c,void *o,CFNotificationName n,const void *obj,CFDictionaryRef info){
 (void)c;(void)n;(void)obj;(void)info;
 if(o==&observer1)++calls[0];else if(o==&observer2)++calls[1];else abort();
}
static void expect(int a,int b){if(calls[0]!=a||calls[1]!=b)abort();}
static void post(CFNotificationCenterRef c,CFStringRef n){CFNotificationCenterPostNotification(c,n,NULL,NULL,true);}
int main(void){
 CFNotificationCenterRef c=CFNotificationCenterGetLocalCenter();
 CFStringRef a=CFSTR("SParamView02424-A"),b=CFSTR("SParamView02424-B");
 void (*mark)(int,const char*)=(void(*)(int,const char*))dlsym(RTLD_DEFAULT,"spv24_mark");
 if(!mark)return 2;
 printf("%" PRIxPTR ",%" PRIxPTR "\n",(uintptr_t)&observer1,(uintptr_t)&observer2);
 mark(0,"control-start");
 CFNotificationCenterAddObserver(c,&observer1,cb,a,NULL,CFNotificationSuspensionBehaviorDeliverImmediately);
 CFNotificationCenterAddObserver(c,&observer1,cb,b,NULL,CFNotificationSuspensionBehaviorDeliverImmediately);
 post(c,a);post(c,b);expect(2,0);
 CFNotificationCenterRemoveObserver(c,&observer1,a,NULL);
 post(c,a);post(c,b);expect(3,0);
 CFNotificationCenterRemoveEveryObserver(c,&observer1);post(c,b);expect(3,0);
 CFNotificationCenterAddObserver(c,&observer2,cb,a,NULL,CFNotificationSuspensionBehaviorDeliverImmediately);
 post(c,a);expect(3,1);
 mark(1,"control-end");puts("CALLBACK_CONTROL_PASS");return 0;
}
#else
static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;
static _Thread_local int recording;
static _Atomic unsigned dropped;
static uint64_t seq;
static int fd=-1;
static void hexstr(const char *s,char *out,size_t cap){
 const char h[]="0123456789abcdef";size_t i=0;
 if(!s){strcpy(out,"-");return;}
 while(*s&&i+2<cap){unsigned v=(unsigned char)*s++;out[i++]=h[v>>4];out[i++]=h[v&15];}
 if(*s){strcpy(out,"!");return;}out[i]=0;
}
static uint64_t record(char kind,uint64_t call,const char *api,CFNotificationCenterRef center,const void *observer,CFStringRef name,const void *object,uintptr_t callback,const void *caller,int cycle,const char *phase){
 if(recording){atomic_fetch_add(&dropped,1);return 0;}
 recording=1;
 char text[256],nhex[513],image[1025],symbol[513],line[4096];
 if(name){if(CFStringGetCString(name,text,sizeof(text),kCFStringEncodingUTF8))hexstr(text,nhex,sizeof(nhex));else strcpy(nhex,"!");}else strcpy(nhex,"-");
 Dl_info info={0};if(caller)dladdr(caller,&info);
 hexstr(info.dli_fname,image,sizeof(image));hexstr(info.dli_sname,symbol,sizeof(symbol));
 uint64_t tid=0;if(pthread_threadid_np(NULL,&tid)!=0)_exit(90);
 if(pthread_mutex_lock(&mu)!=0)_exit(90);
 if(fd<0){const char *p=getenv("SPV24_TRACE");if(!p)_exit(91);fd=open(p,O_WRONLY|O_CREAT|O_APPEND,0600);if(fd<0)_exit(91);}
 uint64_t s=++seq;if(s>100000)_exit(92);
 if(kind=='B')call=s;
 int len=snprintf(line,sizeof(line),"%" PRIu64 ",%" PRIu64 ",%d,%" PRIu64 ",%c,%" PRIu64 ",%s,%" PRIxPTR ",%" PRIxPTR ",%s,%" PRIxPTR ",%" PRIxPTR ",%" PRIxPTR ",%s,%s,%d,%s,%u\n",s,mach_continuous_time(),getpid(),tid,kind,call,api,(uintptr_t)center,(uintptr_t)observer,nhex,(uintptr_t)object,callback,(uintptr_t)caller,image,symbol,cycle,phase,atomic_load(&dropped));
 if(len<=0||(size_t)len>=sizeof(line)||write(fd,line,(size_t)len)!=len)_exit(93);
 if(pthread_mutex_unlock(&mu)!=0)_exit(90);
 recording=0;return s;
}
__attribute__((visibility("default"))) void spv24_mark(int cycle,const char *phase){record('M',0,"MARK",NULL,NULL,NULL,NULL,0,NULL,cycle,phase);}
static void add(CFNotificationCenterRef c,const void *o,CFNotificationCallback cb,CFStringRef n,const void *obj,CFNotificationSuspensionBehavior b){
 uint64_t id=record('B',0,"ADD",c,o,n,obj,(uintptr_t)cb,__builtin_return_address(0),-1,"-");
 CFNotificationCenterAddObserver(c,o,cb,n,obj,b);
 if(id)record('E',id,"ADD",c,o,NULL,obj,(uintptr_t)cb,NULL,-1,"-");
}
static void remove_one(CFNotificationCenterRef c,const void *o,CFNotificationName n,const void *obj){
 uint64_t id=record('B',0,"REMOVE",c,o,n,obj,0,__builtin_return_address(0),-1,"-");
 CFNotificationCenterRemoveObserver(c,o,n,obj);
 if(id)record('E',id,"REMOVE",c,o,NULL,obj,0,NULL,-1,"-");
}
static void remove_all(CFNotificationCenterRef c,const void *o){
 uint64_t id=record('B',0,"REMOVE_ALL",c,o,NULL,NULL,0,__builtin_return_address(0),-1,"-");
 CFNotificationCenterRemoveEveryObserver(c,o);
 if(id)record('E',id,"REMOVE_ALL",c,o,NULL,NULL,0,NULL,-1,"-");
}
#define SPV_INTERPOSE(replacement,original) \
 __attribute__((used)) static const struct {const void *replacement_ptr;const void *original_ptr;} interpose_##original \
 __attribute__((section("__DATA,__interpose")))={(const void*)(uintptr_t)&replacement,(const void*)(uintptr_t)&original}
SPV_INTERPOSE(add,CFNotificationCenterAddObserver);
SPV_INTERPOSE(remove_one,CFNotificationCenterRemoveObserver);
SPV_INTERPOSE(remove_all,CFNotificationCenterRemoveEveryObserver);
#endif
