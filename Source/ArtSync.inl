// Some SMTC publishers update text and cover in separate events.
// Only keep a compact fingerprint of the preceding image, never display it
// for a different release while waiting for the second half of an update.
struct ArtSync {
 wstring key,album,artist;
 ULONGLONG began=0,due=0,stableAt=0;
 uint64_t last=0,candidate=0;
 bool sharedAlbum=false;
 unsigned retry=0;
 static uint64_t tag(const Bytes& b){
   uint64_t v=14695981039346656037ULL;
   for(unsigned char c:b)v=(v^c)*1099511628211ULL;
   return v;
 }
 void change(Track& t,ULONGLONG now){
   if(key==t.key())return;
   sharedAlbum=!album.empty()&&album==t.album&&artist==t.artist;
   key=t.key();album=t.album;artist=t.artist;
   t.image.reset();candidate=0;retry=0;began=now;due=now+170;
 }
 void schedule(ULONGLONG now){
   static constexpr unsigned checks[]={170,430,930,1950,3900};
   while(retry<size(checks)&&began+checks[retry]<=now)++retry;
   due=retry<size(checks)?began+checks[retry]:0;
 }
 void consider(Track& t,shared_ptr<Bytes> bytes,ULONGLONG now){
   schedule(now);if(!bytes||bytes->empty())return;
   if(t.image&&*bytes==*t.image){candidate=0;return;}
   auto id=tag(*bytes);
   if(!last){last=id;t.image=move(bytes);return;}
   if(id==last){
     candidate=0;
     if(sharedAlbum&&now>=began+160)t.image=move(bytes);
     else if(!t.image&&album.empty()&&now>=began+1900)t.image=move(bytes);
     return;
   }
   // The stream may change before the metadata. Confirm the same pair twice.
   if(candidate!=id){candidate=id;stableAt=now;}
   if(now-stableAt>=110){last=id;candidate=0;t.image=move(bytes);return;}
   auto confirm=stableAt+140;
   if(!due||due>confirm)due=confirm;
 }
};
#include "Routing.inl"

