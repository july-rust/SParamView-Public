// 024_25: diagnostic-only, MRC, public NSNotificationCenter method coverage.
#define _DARWIN_C_SOURCE
#import <Foundation/Foundation.h>
#import <objc/runtime.h>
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
static int hits[2], deaths;
@interface SPVObserver25 : NSObject { int index; }
- (instancetype)initIndex:(int)i;
- (void)notice:(NSNotification*)n;
@end
@implementation SPVObserver25
- (instancetype)initIndex:(int)i { if ((self=[super init])) index=i; return self; }
- (void)notice:(NSNotification*)n { (void)n; ++hits[index]; }
- (void)dealloc { ++deaths; [super dealloc]; }
@end
static void expect(int a,int b,int d,int actual,int wanted) {
 if(hits[0]!=a||hits[1]!=b||deaths!=d||actual!=wanted) abort();
}
int main(void) {
 @autoreleasepool {
 NSNotificationCenter *c=[[NSNotificationCenter alloc] init];
 SPVObserver25 *a=[[SPVObserver25 alloc] initIndex:0], *b=[[SPVObserver25 alloc] initIndex:1];
 NSString *n=@"SPV25-A",*m=@"SPV25-B";
 void (*mark)(int,const char*)=(void(*)(int,const char*))dlsym(RTLD_DEFAULT,"spv24_mark");
 __block int blockHits=0;
 if(mark)mark(0,"control-start");
 [c addObserver:a selector:@selector(notice:) name:n object:nil];
 [c addObserver:a selector:@selector(notice:) name:m object:nil];
 [c postNotificationName:n object:nil]; [c postNotificationName:m object:nil]; expect(2,0,0,blockHits,0);
 [c removeObserver:a name:n object:nil];
 [c postNotificationName:n object:nil]; [c postNotificationName:m object:nil]; expect(3,0,0,blockHits,0);
 [c removeObserver:a]; [c postNotificationName:m object:nil]; expect(3,0,0,blockHits,0);
 uintptr_t ap=(uintptr_t)a,bp=(uintptr_t)b; expect(3,0,0,blockHits,0);
 id token=[[c addObserverForName:n object:nil queue:nil usingBlock:^(NSNotification *note){(void)note;++blockHits;}] retain];
 uintptr_t tp=(uintptr_t)token; if(!tp||tp==ap||tp==bp)abort();
 [c postNotificationName:n object:nil]; expect(3,0,0,blockHits,1);
 [c removeObserver:token]; [c postNotificationName:n object:nil]; expect(3,0,0,blockHits,1); [token release]; [a release]; expect(3,0,1,blockHits,1);
 [c addObserver:b selector:@selector(notice:) name:n object:nil]; [c postNotificationName:n object:nil]; expect(3,1,1,blockHits,1);
 if(mark)mark(1,"control-retained");
 [c removeObserver:b]; [b release]; expect(3,1,2,blockHits,1);
 [c release]; if(mark)mark(2,"control-end");
 printf("%" PRIxPTR ",%" PRIxPTR ",%" PRIxPTR "\n",ap,bp,tp);
 puts("CALLBACK_LIFETIME_CONTROL_PASS");
 }
 return 0;
}
#else
typedef void (^NoticeBlock)(NSNotification*);
static void (*orig_add)(id,SEL,id,SEL,NSString*,id);
static id (*orig_block)(id,SEL,NSString*,id,NSOperationQueue*,NoticeBlock);
static void (*orig_remove)(id,SEL,id);
static void (*orig_remove_named)(id,SEL,id,NSString*,id);
static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;
static _Thread_local int recording;
static _Atomic unsigned dropped;
static uint64_t seq;
static int fd=-1, installed;
static void hexstr(const char *s,char *out,size_t cap) {
 const char h[]="0123456789abcdef"; size_t i=0;
 if(!s){strcpy(out,"-");return;}
 while(*s&&i+2<cap){unsigned v=(unsigned char)*s++;out[i++]=h[v>>4];out[i++]=h[v&15];}
 if(*s){strcpy(out,"!");return;}out[i]=0;
}
static uint64_t record(char kind,uint64_t call,const char *api,uintptr_t center,uintptr_t observer,NSString *name,uintptr_t object,SEL selector,const void *caller,int cycle,const char *phase,uintptr_t token,const char *cls) {
 if(recording){atomic_fetch_add(&dropped,1);return 0;}
 recording=1;
 char text[256],nhex[513],image[1025],symbol[513],clhex[513],selhex[513],line[4608];
 if(name){if([name getCString:text maxLength:sizeof(text) encoding:NSUTF8StringEncoding])hexstr(text,nhex,sizeof(nhex));else strcpy(nhex,"!");}else strcpy(nhex,"-");
 Dl_info info={0}; if(caller)dladdr(caller,&info);
 hexstr(info.dli_fname,image,sizeof(image));hexstr(info.dli_sname,symbol,sizeof(symbol));hexstr(cls,clhex,sizeof(clhex));hexstr(selector?sel_getName(selector):NULL,selhex,sizeof(selhex));
 uint64_t tid=0;if(pthread_threadid_np(NULL,&tid)!=0)_exit(90);
 if(pthread_mutex_lock(&mu)!=0)_exit(90);
 if(fd<0){const char *p=getenv("SPV24_TRACE");if(!p)_exit(91);fd=open(p,O_WRONLY|O_CREAT|O_APPEND,0600);if(fd<0)_exit(91);}
 uint64_t s=++seq;if(s>100000)_exit(92);if(kind=='B')call=s;
 int len=snprintf(line,sizeof(line),"%" PRIu64 ",%" PRIu64 ",%d,%" PRIu64 ",%c,%" PRIu64 ",%s,%" PRIxPTR ",%" PRIxPTR ",%s,%" PRIxPTR ",%s,%" PRIxPTR ",%s,%s,%d,%s,%u,%" PRIxPTR ",%s\n",s,mach_continuous_time(),getpid(),tid,kind,call,api,center,observer,nhex,object,selhex,(uintptr_t)caller,image,symbol,cycle,phase,atomic_load(&dropped),token,clhex);
 if(len<=0||(size_t)len>=sizeof(line)||write(fd,line,(size_t)len)!=len)_exit(93);
 if(pthread_mutex_unlock(&mu)!=0)_exit(90);recording=0;return s;
}
__attribute__((visibility("default"))) void spv24_mark(int cycle,const char *phase) {
 if(!installed)_exit(94);
 record('M',0,"MARK",0,0,nil,0,0,NULL,cycle,phase,0,NULL);
}
#define PTR(x) ((uintptr_t)(x))
#define BEGIN(api,o,n,obj,sel) record('B',0,api,PTR(self),PTR(o),n,PTR(obj),sel,__builtin_return_address(0),-1,"-",0,(o)?object_getClassName(o):NULL)
#define END(api,o,obj,sel,t,cls) do{if(call)record('E',call,api,PTR(self),o,nil,obj,sel,NULL,-1,"-",t,cls);}while(0)
static void add(id self,SEL cmd,id o,SEL sel,NSString *n,id obj){
 uintptr_t op=PTR(o),xp=PTR(obj);
 uint64_t call=BEGIN("ADD",o,n,obj,sel);
 orig_add(self,cmd,o,sel,n,obj);
 END("ADD",op,xp,sel,0,NULL);
}
static id add_block(id self,SEL cmd,NSString *n,id obj,NSOperationQueue *q,NoticeBlock b){
 uintptr_t xp=PTR(obj);
 uint64_t call=record('B',0,"ADD_BLOCK",PTR(self),0,n,xp,0,__builtin_return_address(0),-1,"-",0,NULL);
 id token=orig_block(self,cmd,n,obj,q,b);
 END("ADD_BLOCK",0,xp,0,PTR(token),token?object_getClassName(token):NULL);
 return token;
}
static void remove_all(id self,SEL cmd,id o){
 uintptr_t op=PTR(o);
 uint64_t call=BEGIN("REMOVE_ALL",o,nil,nil,0);
 orig_remove(self,cmd,o);
 END("REMOVE_ALL",op,0,0,0,NULL);
}
static void remove_named(id self,SEL cmd,id o,NSString *n,id obj){
 uintptr_t op=PTR(o),xp=PTR(obj);
 uint64_t call=BEGIN("REMOVE",o,n,obj,0);
 orig_remove_named(self,cmd,o,n,obj);
 END("REMOVE",op,xp,0,0,NULL);
}
static Method checked(Class c,SEL sel,unsigned argc,char ret,const char *types){
 // Only methods actually declared on NSNotificationCenter; do not mutate a superclass.
 unsigned count=0;Method *ms=class_copyMethodList(c,&count);Method m=NULL;
 for(unsigned i=0;i<count;i++)if(method_getName(ms[i])==sel){m=ms[i];break;}free(ms);
 if(!m||method_getNumberOfArguments(m)!=argc)_exit(95);
 char buf[128];method_getReturnType(m,buf,sizeof(buf));if(buf[0]!=ret)_exit(95);
 for(unsigned i=0;i<argc;i++){method_getArgumentType(m,i,buf,sizeof(buf));if(buf[0]!=types[i])_exit(95);}
 return m;
}
__attribute__((constructor)) static void install(void){
 Class c=objc_getClass("NSNotificationCenter");if(!c)_exit(95);
 Method a=checked(c,@selector(addObserver:selector:name:object:),6,'v',"@:@:@@");
 Method b=checked(c,@selector(addObserverForName:object:queue:usingBlock:),6,'@',"@:@@@@");
 Method r=checked(c,@selector(removeObserver:),3,'v',"@:@");
 Method n=checked(c,@selector(removeObserver:name:object:),5,'v',"@:@@@");
 orig_add=(void(*)(id,SEL,id,SEL,NSString*,id))method_getImplementation(a);
 orig_block=(id(*)(id,SEL,NSString*,id,NSOperationQueue*,NoticeBlock))method_getImplementation(b);
 orig_remove=(void(*)(id,SEL,id))method_getImplementation(r);
 orig_remove_named=(void(*)(id,SEL,id,NSString*,id))method_getImplementation(n);
 if(!orig_add||!orig_block||!orig_remove||!orig_remove_named)_exit(95);
 method_setImplementation(a,(IMP)add);method_setImplementation(b,(IMP)add_block);
 method_setImplementation(r,(IMP)remove_all);method_setImplementation(n,(IMP)remove_named);
 installed=1;
}
#endif
