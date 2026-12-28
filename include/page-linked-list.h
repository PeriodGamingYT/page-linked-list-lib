#ifndef PAGE_LINKED_LIST_H
#define PAGE_LINKED_LIST_H
	#define PAGE_LINKED_LIST_VERSION 5
	#define PAGE_LINKED_LIST_IS_RELEASE 0

	#if defined(PAGE_LINKED_LIST_INIT_PAGE_FUNC) && \
		defined(PAGE_LINKED_LIST_DEINIT_PAGE_FUNC) && \
		defined(PAGE_LINKED_LIST_BYTES_IN_PAGE_FUNC)
		#define DONT_USE_DEFAULT_IMPL
	#endif

	#if defined(_WIN32) || defined(_WIN64)
		#define USE_WINDOWS_API
	#endif

	#ifdef DONT_USE_DEFAULT_IMPL
		#ifdef USE_WINDOWS_API
			#define WIN32_LEAN_AND_MEAN
			#include <windows.h>
		#else
			#include <sys/mman.h> // mmap(), munmap().
			#include <unistd.h> // sysconf().
		#endif
	#endif

	// NOTE: This single header library is based off of a Gist, whose URL is as
	// follows (But has significantly evolved since then):
	// https://gist.github.com/PeriodGamingYT/75f921f7b66e05100ce1f35da6b51baf
	//
	// NOTE: InitPage and DeinitPage's allocation mechanisms are changed
	// during debugging so that address sanitizer can catch any leaks (malloc
	// and free are intercepted when running with address sanitizer; this is
	// not the case with VirtualAlloc/VirtualFree and mmap/munmap).
	#ifndef PAGE_LINKED_LIST_INIT_PAGE_FUNC
		#ifdef PAGE_LINKED_LIST_DEBUG_MODE
			static uint8_t *DefaultInitPage(size_t byteAmount) {
				uint8_t *result = (uint8_t *)(malloc(byteAmount));
				memset(result, 0, byteAmount);
				return result;
			}
		#else
			static uint8_t *DefaultInitPage(size_t byteAmount) {
				#ifdef USE_WINDOWS_API
					return (uint8_t *)(VirtualAlloc(
						NULL, byteAmount,
						MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
				#else
					return (uint8_t *)(mmap(
						NULL, byteAmount,
						PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS,
						-1, 0));
				#endif
			}
		#endif

		#define PAGE_LINKED_LIST_INIT_PAGE_FUNC DefaultInitPage
	#endif

	#ifndef PAGE_LINKED_LIST_DEINIT_PAGE_FUNC
		#ifdef PAGE_LINKED_LIST_DEBUG_MODE
			static void DefaultDeinitPage(uint8_t **bufferPointer) {
				if(*bufferPointer == NULL) { return; }
				free(*bufferPointer);
				*bufferPointer = NULL;
			}
		#else
			static void DefaultDeinitPage(uint8_t **bufferPointer) {
				if(*bufferPointer == NULL) { return; }
				#ifdef USE_WINDOWS_API
					VirtualFree(*bufferPointer, 0, MEM_RELEASE);
				#else
					munmap(*bufferPointer, 0);
				#endif

				*bufferPointer = NULL;
			}
		#endif

		#define PAGE_LINKED_LIST_DEINIT_PAGE_FUNC DefaultDeinitPage
	#endif

	#ifndef PAGE_LINKED_LIST_BYTES_IN_PAGE_FUNC
		static size_t DefaultBytesInPage() {
			#ifdef USE_WINDOWS_API
				SYSTEM_INFO systemInfo = { 0 };
				GetSystemInfo(&systemInfo);
				return (size_t)(systemInfo.dwPageSize);
			#else
				return sysconf(_SC_PAGE_SIZE);
			#endif
		}

		#define PAGE_LINKED_LIST_BYTES_IN_PAGE_FUNC DefaultBytesInPage
	#endif


	//// Base includes, defines, and typedefs.
	#include <stdint.h>
	#include <stdbool.h>

	// NOTE: Spaces are included between functions to deliniate that the
	// macros are not macros that take a form similar to that of a function.
	#define PAGE_LINKED_LIST_INIT_PAGE(_byteAmount) \
		PAGE_LINKED_LIST_INIT_PAGE_FUNC (_byteAmount)

	#define PAGE_LINKED_LIST_DEINIT_PAGE(_bufferPointer) \
		PAGE_LINKED_LIST_DEINIT_PAGE_FUNC (_bufferPointer)

	#define PAGE_LINKED_LIST_BYTES_IN_PAGE_AMOUNT() \
		PAGE_LINKED_LIST_BYTES_IN_PAGE_FUNC ()

	#define USE_DEFAULT_CAP ((size_t)(-1))

	//// Single header structs and forward/unfilled function declarations.

	// NOTE: A convention for Slice/SliceRef is that byteAmount will exclude
	// byteAmount and prevByteAmount.
	//
	// NOTE: For string slices, byteAmount will include the null terminator,
	// but since SliceRef doesn't necessarily need a null terminator (nor does
	// Slice, but since Slice is found in PageHeaders, null terminators are the
	// norm for Slices). So when copying from a SliceRef into a Slice, do not
	// copy over the null terminator, instead, you must put the null
	// terminator in manually.
	//
	// NOTE: If you are making an extension to a Slice, then make your struct
	// first as:
	// typedef struct YourStruct { union {
	// 	Slice slice;
	// 	struct {
	// 		uint8_t byteAmount, prevByteAmount;
	// 		// Other properties go here.
	// 	};
	// }; } MyStruct;
	//
	// After this, for allocation purposes, make this function:
	// // NOTE: sizeof(MyStruct) + ... - sizeof(Slice) isn't needed, and also
	// // won't work for tagged unions that vary in size. If this is the case,
	// // forgo using the above and just compute the size of your struct
	// // excluding the Slice manually.
	// size_t ByteAmountForMyStruct() {
	// 	return sizeof(MyStruct) + /* FAM stuff, if any. */ - sizeof(Slice);
	// }
	//
	// If you are going to make any functions that get the size of your FAM,
	// then make sure to subtract sizeof(Slice) to isolate the byte amount of
	// just your struct as well as any other things you need to subtract
	// and isolate against.
	//
	// NOTE: Just to clarify, byteAmount (and by extension, prevByteAmount)
	// encompass *ALL* of the bytes in a slice, not just the user data in a
	// slice, meaning byteAmount and prevByteAmount are counted towards the
	// total byte amount in byteAmount.
	typedef struct Slice {

		// NOTE: prevByteAmount makes it possible to pop things off of the
		// stack of Slices for a given page.
		//
		// NOTE: Since the custom size elements shouldn't be seperated, the
		// buffer isn't a pointer, but instead it's attached to the end of a
		// Slice.
		uint8_t byteAmount, prevByteAmount, buffer[];
	} Slice;

	#define MAX_SLICE_BYTE_AMOUNT 255
	#define MAX_SLICE_BUFFER_BYTE_AMOUNT \
		(MAX_SLICE_BYTE_AMOUNT - sizeof(Slice))

	size_t BufferByteAmountInSlice(size_t);
	size_t ByteAmountInSlice(size_t);
	size_t StringByteAmountInSlice(size_t);

	// NOTE: The input for the byte amount does not include the null
	// terminator.
	size_t ByteAmountForStringSlice(size_t);

	typedef struct PageHeader { union {
		Slice slice;
		struct {
			uint8_t byteAmount, prevByteAmount, elementByteAmount;
			uint16_t elementAmount, elementCap;
			struct PageHeader *prev, *next;

			// NOTE: This is so that slices can put in a prevByteAmount.
			uint8_t *lastElementsAdded;
		};
	}; } PageHeader;

	PageHeader *InitPageHeader(size_t, size_t);
	PageHeader *InitPageHeaderFromHeader(PageHeader *);
	void DeinitPageHeader(PageHeader **);
	uint8_t *FirstElementInPage(PageHeader *);
	uint8_t *NthElementInPage(PageHeader *, size_t);
	uint8_t *LastElementInPage(PageHeader *);
	uint8_t *AddElementsToPage(PageHeader *, size_t);

	typedef struct PageLinkedList {
		PageHeader *head, *tail;
		size_t defaultPageByteCap, defaultElementByteAmount;
	} PageLinkedList;

	PageLinkedList InitPageLinkedList(size_t, size_t);
	void DeinitPageLinkedList(PageLinkedList *);
	PageHeader *AddPageToLinkedList(PageLinkedList *, PageHeader *);
	PageHeader *AddNewPageToLinkedList(PageLinkedList *);
	void RemovePageFromLinkedList(PageLinkedList *);
	uint8_t *AddElementsToPageLinkedList(PageLinkedList *, size_t);

	// NOTE: Removing an element amount over the current page's element amount
	// will go to the next page and work on the remaining element amounts left.
	// If all pages are exhausted, then the function will return early and not
	// error.
	void RemoveElementsFromPageLinkedList(PageLinkedList *, size_t);

	typedef struct PageLinkedListIter {
		PageLinkedList *linkedList;
		PageHeader *pageHeader;
		uint8_t *element; size_t elementIndex;
	} PageLinkedListIter;

	// NOTE: I don't know how to feel about this, but Init/Deinit implies a
	// memory allocation is happening. However, this is not the case here, as
	// everything about an iterator lives solely on the stack.
	PageLinkedListIter InitPageLinkedListIter(PageLinkedList *);
	void DeinitPageLinkedListIter(PageLinkedListIter *);
	bool NextPageInLinkedListIter(PageLinkedListIter *, size_t);
	bool NextElementInLinkedListIter(PageLinkedListIter *, size_t);

	size_t TotalElementAmountOfPageLinkedList(PageLinkedList *);
	uint8_t *NthElementInPageLinkedList(PageLinkedList *, size_t);

	// NOTE: If you want to use something akin to Slice but have
	// no Slice to actually point to, you can use this. However, since
	// SliceRef doesn't have functionality to be utilized by AddTo() type
	// functions, nor does it need to, is lacks prevByteAmount.
	//
	// NOTE: The byteAmount of SliceRef will imitate the byteAmount for Slice
	// in order to maintain compatability with Slice functions such as
	// Get...AmountIn...(), and ByteAmountFor...().
	//
	// TODO: Find a better name for this, since this doesn't always have to
	// do with slices, and acts more like a fat pointer.
	typedef struct SliceRef {
		size_t byteAmount;

		// NOTE: This is meant for string SliceRefs, where zeroByteAmount = 1,
		// totalByteAmount != byteAmount + zeroByteAmount, nonzeroByteAmount =
		// byteAmount - zeroByteAmount.
		//
		// TODO?: Bit of a bad solution; better solutions will be able to
		// better expand upon on how to copy slice refs without needing
		// functions that require the user to remember the "type" of slice they
		// are copying, which in some cases is not an option. But also, it will
		// suffice for now.
		size_t zeroByteAmount;
		uint8_t *buffer;
	} SliceRef;

	// NOTE: These functions will not copy if the byteAmount of the two
	// SliceRefs don't match (or zeroByteAmount, for that matter).
	//
	// NOTE: First SliceRef not shortened in order to remove ambiguity.
	void CopySliceRefToRef(SliceRef, SliceRef);

	// NOTE: This will only store the size of the pointer, not the size of
	// the reference the pointer is actually pointing to.
	#define SLICE_REF_FROM_VAR(_var) \
		(SliceRef) { \
			.byteAmount = sizeof(_var), \
			.buffer = (uint8_t *)(&(_var)) \
		}

	// NOTE: These function's buffer pointers point back to their arguments.
	// As such, ensure that they are readily available to whatever relevant
	// functions will use them.
	bool AreSliceRefsEqual(SliceRef, SliceRef);
	SliceRef SliceIntoRef(Slice *);

	// NOTE: Since this is pointing at a string, whether a constant or pointing
	// to slice buffer, since it starts pointing at the string itself, no
	// byte amount accomodating a slice is included.
	SliceRef SliceRefFromCString(uint8_t *);

	// NOTE: This suite of functions below will only work if .bytesPerElement
	// == sizeof(uint8_t).

	// For PageHeader.
	Slice *AddSliceToPage(PageHeader *, size_t);
	SliceRef SliceRefFromPageHeader(PageHeader *);

	// For PageLinkedList.
	Slice *AddSliceToPageLinkedList(PageLinkedList *, size_t);
	bool NextSliceInLinkedListIter(PageLinkedListIter*, size_t);

	// NOTE: Since this function can't assume that all elements will be evenly
	// spaced out, it must go through the elements one by one and not make
	// any assumptions about spacing. As such, it's advised to use this
	// function sparingly as it can cause performance issues.
	Slice *NthSliceInPageLinkedList(PageLinkedList *, size_t);

	// NOTE: Since Slice is required to be continuous, it can't be extended to
	// another page. As such, the builder only works on PageHeaders but does
	// allow the user to Init a builder from a PageLinkedList.
	typedef struct SliceBuilder {
		PageHeader *header; Slice *slice;
	} SliceBuilder;

	SliceBuilder InitSliceBuilderFromPageHeader(PageHeader *);
	SliceBuilder InitSliceBuilder(PageLinkedList *);

	// NOTE: If src is empty, uninit memory is given back.
	uint8_t *AddToSliceBuilder(SliceBuilder *, size_t, uint8_t *);
	uint8_t *AddSliceRefToBuilder(SliceBuilder *, SliceRef);
	uint8_t *AddSliceToBuilder(SliceBuilder *, Slice *);

	// TODO?: Instead of just a uint8_t, use these for parameters:
	// uint64_t value, size_t valueByteAmount, size_t valueAmount
	uint8_t *AddConstToSliceBuilder(SliceBuilder *, uint8_t, size_t);
#endif

// NOTE: This is put outside of the guard clause because a user might include
// only the header part and then in another file include the implementation
// part.
#ifdef PAGE_LINKED_LIST_IMPL
	size_t BufferByteAmountInSlice(size_t byteAmount) {
		if(byteAmount < sizeof(Slice)) { return 0; }
		return byteAmount - sizeof(Slice);
	}

	size_t ByteAmountForSlice(size_t bufferByteAmount) {
		return sizeof(Slice) + bufferByteAmount;
	}

	size_t StringByteAmountInSlice(size_t byteAmount) {
		if(byteAmount < sizeof(Slice) + sizeof(uint8_t)) { return 0; }
		return (
			BufferByteAmountInSlice(byteAmount) -
			sizeof(uint8_t) // Null terminator.
		);
	}

	size_t ByteAmountForStringSlice(size_t stringByteAmount) {
		return ByteAmountForSlice(
			stringByteAmount + sizeof(uint8_t) // Null terminator.
		);
	}


	static PageHeader *InitPageForPageHeader(size_t pageByteCap) {
		if(pageByteCap == USE_DEFAULT_CAP) {
			pageByteCap = PAGE_LINKED_LIST_BYTES_IN_PAGE_AMOUNT();
		}

		uint8_t *buffer = PAGE_LINKED_LIST_INIT_PAGE(pageByteCap);
		if(buffer == NULL) { return NULL; }

		return (PageHeader *)(buffer);
	}

	PageHeader *InitPageHeader(size_t pageByteCap, size_t elementByteAmount) {
		PageHeader *header = InitPageForPageHeader(pageByteCap);
		if(header == NULL) { return NULL; }

		*header = (PageHeader) {
			.byteAmount = sizeof(PageHeader),
			.elementByteAmount = elementByteAmount
		};

		header->elementCap = (
			(pageByteCap - header->byteAmount) / elementByteAmount);

		return header;
	}

	PageHeader *InitPageHeaderFromHeader(PageHeader *header) {
		PageHeader *newHeader = InitPageForPageHeader(
			header->elementCap * header->elementByteAmount +
			header->byteAmount);

		if(newHeader == NULL) { return NULL; }

		*newHeader = *header;
		newHeader->elementAmount = 0;
		newHeader->prev = NULL;
		newHeader->next = NULL;
		return newHeader;
	}

	void DeinitPageHeader(PageHeader **header) {
		PAGE_LINKED_LIST_DEINIT_PAGE((uint8_t **)(header));
	}

	uint8_t *FirstElementInPage(PageHeader *header) {
		return &(((uint8_t *)(header))[header->byteAmount]);
	}

	uint8_t *NthElementInPage(PageHeader *header, size_t index) {
		if(header->index >= header->elementAmount) { return NULL; }
		return &FirstElementInPage(header)[index * header->elementByteAmount];
	}

	uint8_t *LastElementInPage(PageHeader *header) {
		return NthElementInPage(header, header->elementAmount - 1);
	}

	uint8_t *AddElementsToPage(PageHeader *header, size_t addAmount) {
		if(header->elementAmount + addAmount > header->elementCap) {
			return NULL;
		}

		uint8_t *result = NthElementInPage(header, header->elementAmount);
		header->elementAmount += addAmount;
		header->lastElementsAdded = result;
		return result;
	}


	PageLinkedList InitPageLinkedList(
		size_t pageByteCap, size_t elementByteAmount
	) {
		if(pageByteCap == USE_DEFAULT_CAP) {
			pageByteCap = PAGE_LINKED_LIST_BYTES_IN_PAGE_AMOUNT();
		}

		return (PageLinkedList) {
			.defaultPageByteCap = pageByteCap,
			.defaultElementByteAmount = elementByteAmount
		};
	}

	void DeinitPageLinkedList(PageLinkedList *linkedList) {
		for(
			PageHeader *header = linkedList->head;
			header != NULL;
			/* ... */
		) {
			PageHeader *next = header->next;
			DeinitPageHeader(&next);
			header = next;
		}
	}

	PageHeader *AddPageToLinkedList(
		PageLinkedList *linkedList, PageHeader *header
	) {
		if(linkedList->head == NULL) {
			linkedList->head = header;
		}

		if(linkedList->tail != NULL) {
			linkedList->tail->next = header;
			header->prev = linkedList->tail;
		}

		linkedList->tail = header;
		return linkedList->tail;
	}

	PageHeader *AddNewPageToLinkedList(PageLinkedList *linkedList) {
		PageHeader *header = linkedList->head == NULL
			? InitPageHeader(
				linkedList->defaultPageByteCap,
				linkedList->defaultElementByteAmount)

			: InitPageHeaderFromHeader(linkedList->tail);

		return AddPageToLinkedList(linkedList, header);
	}

	void RemovePageFromLinkedList(PageLinkedList *linkedList) {
		PageHeader *newTail = linkedList->tail->prev;
		DeinitPageHeader(&linkedList->tail);

		if(newTail == NULL) {
			linkedList->head = NULL;
			return;
		}

		linkedList->tail = newTail;
	}

	// TODO?: Add elements across pages.
	static void AccomodateForNewElementsInPageLinkedList(
		PageLinkedList *linkedList, size_t elementAmount
	) {
		if(linkedList->head == NULL) { AddNewPageToLinkedList(linkedList); }
		PageHeader *tail = linkedList->tail;
		size_t elementAmountAfterAddition = (
			tail->elementAmount + elementAmount);

		if(
			tail->elementCap <
			tail->elementAmount + elementAmountAfterAddition) {
			AddNewPageToLinkedList(linkedList);
		}
	}

	uint8_t *AddElementsToPageLinkedList(
		PageLinkedList *linkedList, size_t elementAmount
	) {
		AccomodateForNewElementsInPageLinkedList(linkedList, elementAmount);
		return AddElementsToPage(linkedList->tail, elementAmount);
	}

	void RemoveElementsFromPageLinkedList(
		PageLinkedList *linkedList, size_t elementAmount
	) {
		while(linkedList->tail != NULL && elementAmount > 0) {
			if(linkedList->tail->elementAmount > elementAmount) {
				linkedList->tail->elementAmount -= elementAmount;
				return;
			}

			elementAmount -= linkedList->tail->elementAmount;
			RemovePageFromLinkedList(linkedList);
		}
	}


	PageLinkedListIter InitPageLinkedListIter(PageLinkedList *linkedList) {
		return (PageLinkedListIter) { .linkedList = linkedList };
	}

	void DeinitPageLinkedListIter(PageLinkedListIter *iter) {
		*iter = (PageLinkedListIter) { 0 };
	}

	bool NextPageInLinkedListIter(
		PageLinkedListIter *iter, size_t advancePageAmount
	) {
		if(iter->pageHeader == NULL && advancePageAmount >= 1) {
			iter->pageHeader = iter->linkedList->head;
			advancePageAmount--;
		}

		for(
			;
			advancePageAmount > 0 && iter->pageHeader != NULL;
			advancePageAmount--) {
			iter->pageHeader = iter->pageHeader->next;
		}

		return iter->pageHeader != NULL;
	}

	static void AdvanceFirstElementInPageForIter(
		PageLinkedListIter *iter, size_t *advanceElementAmount
	) {
		iter->element = FirstElementInPage(iter->pageHeader);
		iter->elementIndex = 0;
		(*advanceElementAmount)--;
	}

	bool NextElementInLinkedListIter(
		PageLinkedListIter *iter, size_t advanceElementAmount
	) {
		if(iter->pageHeader == NULL) {
			NextPageInLinkedListIter(iter, 1);

			// NOTE: Most likely true and safe to assume as an invariant, but
			// semantics wise it sends a message about the intent of this if
			// and the if below this if.
			iter->element = NULL;
		}

		// NOTE: As a consequence of choice of design in regards to *Init()
		// functions being able to allocate at most, all logic after a struct
		// has been called by an Init function  has to be done in a lazy
		// fashion. As a consequence, the first advancement is loading in the
		// element into the iterator. This has a few effects in the logic of
		// iteration:
		if(iter->element == NULL && advanceElementAmount >= 1) {
			AdvanceFirstElementInPageForIter(iter, &advanceElementAmount);
		}

		while(advanceElementAmount > 0 && iter->pageHeader != NULL) {
			if(

				// NOTE: elementIndex is zero based. If an index of zero is
				// a valid index, that must mean the size is 1, so a valid
				// index $i implies a size of at least $i + 1. Since size
				// comparisons are dealt in one-based numbers as convention, I
				// account for this by adding elementIndex (zero-based) by 1.
				(iter->elementIndex + 1) + advanceElementAmount <=
				iter->pageHeader->elementAmount
			) {
				iter->element += (
					iter->pageHeader->elementByteAmount *
					advanceElementAmount);

				iter->elementIndex += advanceElementAmount;
				return true;
			}

			// NOTE: Convert elementIndex to one-based by adding it by 1. Also
			// adding by 1 when elementIndex is zero is also intentional,
			// since that implies that the iterator already advanced by 1
			// element, and therefore going by the elementAmount will skip
			// ahead by 1. If the end of the page is reached, then nothing
			// is subtracted off since that will happen when the new page is
			// loaded in.
			advanceElementAmount -= iter->pageHeader->elementAmount - (
				iter->elementIndex + 1);

			iter->pageHeader = iter->pageHeader->next;
			if(iter->pageHeader == NULL) {
				DeinitPageLinkedListIter(iter);
				break;
			}

			AdvanceFirstElementInPageForIter(iter, &advanceElementAmount);
		}

		return iter->pageHeader != NULL;
	}

	size_t TotalElementAmountOfPageLinkedList(PageLinkedList *linkedList) {
		PageLinkedListIter iter = InitPageLinkedListIter(linkedList);
		size_t result = 0;
		while(NextPageInLinkedListIter(&iter, 1)) {
			result += iter.pageHeader->elementAmount;
		}

		return result;
	}

	uint8_t *NthElementInPageLinkedList(
		PageLinkedList *linkedList, size_t index
	) {
		PageLinkedListIter iter = InitPageLinkedListIter(linkedList);

		// NOTE: Since the first iteration will only load in the page, index
		// 0 must have at least one iteration passed in. Likewise, every index,
		// in order to be loaded in correctly, must also be added by 1.
		NextElementInLinkedListIter(&iter, index + 1);
		return iter.element;
	}

	void CopySliceRefToRef(SliceRef srcRef, SliceRef destRef) {
		if(srcRef.byteAmount != destRef.byteAmount) { return; }

		size_t nonzeroByteAmount = srcRef.byteAmount - srcRef.zeroByteAmount;
		for(int i = 0; i < nonzeroByteAmount; i++) {
			destRef.buffer[i] = srcRef.buffer[i];
		}

		for(int i = nonzeroByteAmount - 1; i < srcRef.byteAmount; i++) {
			destRef.buffer[i] = 0;
		}

		destRef.zeroByteAmount = 1;
	}

	bool AreSliceRefsEqual(SliceRef a, SliceRef b) {
		if(
			a.byteAmount != b.byteAmount ||
			a.zeroByteAmount != b.zeroByteAmount
		) { return false; }

		for(int i = 0; i < a.byteAmount - sizeof(Slice); i++) {
			if(a.buffer[i] != b.buffer[i]) { return false; }
		}

		return true;
	}

	SliceRef SliceIntoRef(Slice *element) {
		return (SliceRef) {
			.byteAmount = element->byteAmount,
			.buffer = &element->buffer[0]
		};
	}

	SliceRef SliceRefFromCString(uint8_t *string) {
		int stringCharAmount = 0;
		for(; string[stringCharAmount] != 0; stringCharAmount++);
		return (SliceRef) {
			.byteAmount = stringCharAmount + sizeof(uint8_t),

			// NOTE: This is for the null terminator.
			.zeroByteAmount = sizeof(uint8_t),
			.buffer = &string[0]
		};
	}

	// For PageLinkedList.
	static size_t ElementAmountToFitByteAmount(
		size_t elementByteAmount, size_t byteAmount
	) {

		// NOTE: I know that it's going to be 1 or 0 anyway; hopefully the
		// compiler is smart enough to see that. This is kept for semantic
		// reasons.
		size_t remainder = byteAmount % elementByteAmount != 0 ? 1 : 0;
		return (size_t)(byteAmount / elementByteAmount) + remainder;
	}

	Slice *AddSliceToPageLinkedList(
		PageLinkedList *linkedList, size_t bufferByteAmount
	) {
		AccomodateForNewElementsInPageLinkedList(
			linkedList, ElementAmountToFitByteAmount(
				linkedList->tail == NULL
					? linkedList->defaultElementByteAmount
					: linkedList->tail->elementByteAmount,

				ByteAmountForSlice(bufferByteAmount)));

		return AddSliceToPage(linkedList->tail, bufferByteAmount);
	}

	void RemoveSlicesFromPageLinkedList(
		PageLinkedList *linkedList, size_t sliceAmount
	) {
		PageHeader *header = linkedList->tail;
		Slice *slice = NULL;
		for(int i = 0; header != NULL && i < sliceAmount; i++) {
			Slice *nextSlice
		}
	}

	// For PageLinkedListIter.
	bool NextSliceInLinkedListIter(
		PageLinkedListIter *iter, size_t increaseAmount
	) {
		if(iter->element == NULL) {
			if(!NextElementInLinkedListIter(iter, 1)) { return false; }
			increaseAmount--;
		}

		for(int i = 0; i < increaseAmount; i++) {
			Slice *element = (Slice *)(iter->element);
			if(!NextElementInLinkedListIter(
				iter, ElementAmountToFitByteAmount(
					iter->pageHeader->elementByteAmount, element->byteAmount))
			) {
				return false;
			}
		}

		return true;
	}

	Slice *NthSliceInPageLinkedList(
		PageLinkedList *linkedList, size_t index
	) {
		PageLinkedListIter iter = InitPageLinkedListIter(linkedList);
		if(!NextSliceInLinkedListIter(&iter, index + 1)) { return NULL; }
		return (Slice *)(iter.element);
	}

	// For PageHeader.
	Slice *AddSliceToPage(PageHeader *header, size_t bufferByteAmount) {
		if(bufferByteAmount > MAX_SLICE_BUFFER_BYTE_AMOUNT) { return NULL; }
		size_t sliceByteAmount = ByteAmountForSlice(bufferByteAmount);
		size_t prevByteAmount = header->lastElementsAdded == NULL
			? 0 : ((Slice *)(header->lastElementsAdded))->byteAmount;

		Slice *slice = (Slice *)(AddElementsToPage(
			header, ElementAmountToFitByteAmount(
				header->elementByteAmount, sliceByteAmount)));

		*slice = (Slice) {
			.byteAmount = sliceByteAmount, .prevByteAmount = prevByteAmount
		};

		return slice;
	}

	SliceRef SliceRefFromPageHeader(PageHeader *header) {
		return (SliceRef) {
			.byteAmount = header->elementAmount * header->elementByteAmount,
			.buffer = FirstElementInPage(header)
		};
	}


	SliceBuilder InitSliceBuilderFromPageHeader(PageHeader *header) {
		return (SliceBuilder) { .header = header };
	}

	SliceBuilder InitSliceBuilder(PageLinkedList *linkedList) {
		if(linkedList->head == NULL) { AddNewPageToLinkedList(linkedList); }
		return InitSliceBuilderFromPageHeader(linkedList->tail);
	}

	uint8_t *AddToSliceBuilder(
		SliceBuilder *builder, size_t byteAmount, uint8_t *src
	) {
		if(builder->slice == NULL) {
			builder->slice = AddSliceToPage(builder->header, 0);
			if(builder->slice == NULL) { return NULL; }
		}

		// NOTE: Placing this after the inital slice init check is intentional.
		// This means that users can pre-emptively allocate the first bit of a
		// slice without having to add anything.
		if(byteAmount == 0) { return NULL; }

		uint8_t *result = AddElementsToPage(
			builder->header, ElementAmountToFitByteAmount(
				builder->header->elementByteAmount, byteAmount));

		if(result == NULL) { return NULL; }

		builder->slice->byteAmount += byteAmount;

		// NOTE: having a non-null return if the user gives a NULL slice is
		// intentional, since this means they can get uninitialized memory if
		// they need it, as is the case with, for example,
		// AddConstToSliceBuilder.
		if(src != NULL) { memcpy(&result[0], &src[0], byteAmount); }
		return result;
	}

	uint8_t *AddSliceRefToBuilder(SliceBuilder *builder, SliceRef ref) {

		// NOTE: Since strings are likely to be concatenated together, any null
		// terminator is removed.
		return AddToSliceBuilder(
			builder, ref.byteAmount - ref.zeroByteAmount, &ref.buffer[0]);
	}

	uint8_t *AddSliceToBuilder(SliceBuilder *builder, Slice *slice) {
		return AddToSliceBuilder(
			builder, slice->byteAmount, &slice->buffer[0]);
	}

	uint8_t *AddConstToSliceBuilder(
		SliceBuilder *builder, uint8_t value, size_t byteAmount
	) {

		// NOTE: Won't return NULL necessarily, just will give back uninit
		// memory which, since we are initializing it with a constant, doesn't
		// matter to us anyway.
		uint8_t *result = AddToSliceBuilder(builder, byteAmount, NULL);
		if(result == NULL) { return NULL; }
		memset(&result[0], value, byteAmount);
		return result;
	}
#endif
