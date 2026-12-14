typedef struct Index Index;
struct Index { char pad[0x28]; Index *pNext; char pad2[0x62-0x30]; unsigned char onError; };
struct Table { Index *pIndex; };
void reorder(struct Table *pTab)
{
  Index **ppFrom; Index *pThis;
  for(ppFrom=&pTab->pIndex; (pThis = *ppFrom)!=0; ppFrom=&pThis->pNext){
    Index *pNext;
    if( pThis->onError!=5 ) continue;
    while( (pNext = pThis->pNext)!=0 && pNext->onError!=5 ){
      *ppFrom = pNext;
      pThis->pNext = pNext->pNext;
      pNext->pNext = pThis;
      ppFrom = &pNext->pNext;
    }
    break;
  }
}
