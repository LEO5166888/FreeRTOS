/* 定義一些linked list會用到的函式 */

#include "FreeRTOS.h"
#include "list.h"

/*--- 1. Head Node初始化 ------------------------------------------------ */
void vListInitialise( List_t * const pxList )
{
    pxList->pxIndex = ( ListItem_t * ) &( pxList->xListEnd );
    pxList->xListEnd.xItemValue = portMAX_DELAY;
    pxList->xListEnd.pxNext = ( ListItem_t * ) &( pxList->xListEnd );
    pxList->xListEnd.pxPrevious = ( ListItem_t * ) &( pxList->xListEnd );
    pxList->uxNumberOfItems = ( unsigned int ) 0U;
}

/*--- 2. 將Node初始化------------------------------------------------ */
void vListInitialiseItem( ListItem_t * const pxItem )
{
    pxItem->pvContainer = NULL;
}


/*--- 3. 將Node按優先級插入------------------------------------------------ */
void vListInsert( List_t * const pxList, ListItem_t * const pxNewListItem )
{
    ListItem_t *pxIterator;
    const TickType_t xValueOfInsertion = pxNewListItem->xItemValue;
    if( xValueOfInsertion == portMAX_DELAY )
    {
        pxIterator = pxList->xListEnd.pxPrevious;
    }
    else
    {
        for( pxIterator = ( ListItem_t * ) &( pxList->xListEnd ); 
             pxIterator->pxNext->xItemValue <= xValueOfInsertion; 
             pxIterator = pxIterator->pxNext )
        {
        }
    }
    pxNewListItem->pxNext = pxIterator->pxNext;
    pxNewListItem->pxNext->pxPrevious = pxNewListItem;
    pxNewListItem->pxPrevious = pxIterator;
    pxIterator->pxNext = pxNewListItem;

    pxNewListItem->pvContainer = ( void * ) pxList;
    ( pxList->uxNumberOfItems )++;
}

/*--- 4. 將Node插入List尾巴 ------------------------------------------------ */
void vListInsertEnd( List_t * const pxList, ListItem_t * const pxNewListItem )
{
    ListItem_t * const pxIndex = pxList->pxIndex;

    /* 根據 pxIndex 找到末尾並插入 */
    pxNewListItem->pxNext = pxIndex;
    pxNewListItem->pxPrevious = pxIndex->pxPrevious;

    pxIndex->pxPrevious->pxNext = pxNewListItem;
    pxIndex->pxPrevious = pxNewListItem;

    /* 更新擁有者容器 */
    pxNewListItem->pvContainer = ( void * ) pxList;

    /* 列表計數加一 */
    ( pxList->uxNumberOfItems )++;
}

/*--- 4. 將Node從list中刪除------------------------------------------------ */
UBaseType_t uxListRemove( ListItem_t * const pxItemToRemove )
{
    /* 1. 找出這個節點目前隸屬於哪一個 List 容器 */
    List_t * const pxList = ( List_t * ) pxItemToRemove->pvContainer;

    /* 2. 雙向鏈結串列的經典操作：將自己從前後節點的交織中「脫鉤」 */
    pxItemToRemove->pxNext->pxPrevious = pxItemToRemove->pxPrevious;
    pxItemToRemove->pxPrevious->pxNext = pxItemToRemove->pxNext;

    /* 3. 如果 List 的總管索引（pxIndex）剛好指向自己，
          要把索引往前移一個，否則下一次遍歷會指向空指標 */
    if( pxList->pxIndex == pxItemToRemove )
    {
        pxList->pxIndex = pxItemToRemove->pxPrevious;
    }

    /* 4. 將自己的容器指標清空，代表自己現在是自由之身（不屬於任何 List） */
    pxItemToRemove->pvContainer = NULL;
    
    /* 5. 該 List 的總節點數量減 1 */
    ( pxList->uxNumberOfItems )--;

    /* 6. 回傳移除後，該列表還剩下多少人 */
    return pxList->uxNumberOfItems;
}

