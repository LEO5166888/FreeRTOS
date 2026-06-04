/* 定義linked list的數據結構 */

#ifndef LIST_H
#define LIST_H

#include "portmacro.h"

/* --- 1. 定義linked list的數據結構 --------------------------------------------------------------- */
/* --- listitem---- */
struct xLIST_ITEM
{
	TickType_t xItemValue; /* 優先級 */
	struct xLIST_ITEM *pxNext;
	struct xLIST_ITEM *pxPrevious;
	void * pxOwner;
	void * pvContainer;
}; 
typedef struct xLIST_ITEM ListItem_t;

/* --- Minilistitem --- */
struct xMINI_LIST_ITEM
{
	TickType_t xItemValue;
	struct xLIST_ITEM *pxNext;
	struct xLIST_ITEM *pxPrevious;
}; 
typedef struct xMINI_LIST_ITEM miniListItem_t;


/* --- 定義list head node --- */
typedef struct xLIST
{
	unsigned int uxNumberOfItems; /* 目前列表裡的結點數量 */
	ListItem_t * pxIndex; /* 索引：用於遍歷列表（如指向當前正在執行的任務） */
	miniListItem_t xListEnd; /* 放尾巴節點 */
}List_t;


/* 設定列表項的擁有者 (通常指向 TCB) */
#define listSET_LIST_ITEM_OWNER( pxListItem, pxNewOwner ) \
    ( ( pxListItem )->pxOwner = ( void * ) ( pxNewOwner ) )
			
#define listSET_LIST_ITEM_VALUE( pxListItem, xValue ) \
    ( ( pxListItem )->xItemValue = ( xValue ) )
		
#define listGET_LIST_ITEM_VALUE( pxListItem ) \
    ( ( pxListItem )->xItemValue )

#define listLIST_IS_EMPTY( pxList ) \
    ( ( BaseType_t ) ( ( pxList )->uxNumberOfItems == ( UBaseType_t ) 0 ) )		
		
#define listGET_OWNER_OF_HEAD_ENTRY( pxList )  ( (&( ( pxList )->xListEnd ))->pxNext->pxOwner )

			
		
/* --- 2. 先宣告一下之後要在list.c定義的一些函數 --- */

void vListInitialise( List_t * const pxList ); /* List初始化 */
void vListInitialiseItem( ListItem_t * const pxItem ); /* ListItem初始化 */
void vListInsert( List_t * const pxList, ListItem_t * const pxNewListItem ); /* node插入 */
void vListInsertEnd( List_t * const pxList, ListItem_t * const pxNewListItem ); /* 將Node插入到List最後 */
		/* 補在 list.h 的函數宣告區 */
UBaseType_t uxListRemove( ListItem_t * const pxItemToRemove );

		

/* * 獲取鏈表中下一個節點的擁有者 (TCB)
 * 用於同優先級任務的輪轉調度
 */
#define listGET_OWNER_OF_NEXT_ENTRY( pxTCB, pxList )                                \
{                                                                                   \
    List_t * const pxConstList = ( pxList );                                        \
    /* 移動索引到下一個節點 */                                                         \
    ( pxConstList )->pxIndex = ( pxConstList )->pxIndex->pxNext;                    \
    /* 如果索引指向了末尾節點 (xListEnd)，則跳過它，指向第一個真正的任務節點 */           \
    if( ( pxConstList )->pxIndex == ( ListItem_t * ) &( ( pxConstList )->xListEnd ) ) \
    {                                                                               \
        ( pxConstList )->pxIndex = ( pxConstList )->pxIndex->pxNext;                \
    }                                                                               \
    /* 獲取當前節點的擁有者 (即 TCB 指針) */                                           \
    ( pxTCB ) = ( pxConstList )->pxIndex->pxOwner;                                  \
}

/* 補上獲取當前鏈結串列節點數量的巨集 */
#define listCURRENT_LIST_LENGTH( pxList ) ( ( pxList )->uxNumberOfItems )

#endif
