#include <page-linked-list-lib.h>

#define PAGE_LINKED_LIST_IMPL
#include <page-linked-list.h>

#include <stdio.h>

int main() {

	// NOTE: This is meant to demonstrate the usage of PageLinkedList and also
	// act as a test suite.
	PageLinkedList linkedList = InitPageLinkedList(
		USE_DEFAULT_CAP, sizeof(int)); {
		for(int i = 0; i < 200000; i++) {
			int *element = (int *)(AddElementsToPageLinkedList(
				&linkedList, 1));

			*element = i;
		}

		PageLinkedListIter iter = InitPageLinkedListIter(&linkedList);

		while(NextElementInLinkedListIter(&iter, 1)) {

			// NOTE: This is commented out because printing all these out takes
			// a fair bit of time, printing is slow (Thanks to Microslop!, see
			// refterm).
			// printf("%d\n", *(int *)(iter.element));
		}

		for(int i = 0; /* ... */; i += 1000) {
			int *element = (int *)(NthElementInPageLinkedList(&linkedList, i));

			if(element == NULL) { break; }

			// NOTE: This print statement won't necessarily slow the program
			// down, but it can clog up the terminal output buffer. As such,
			// it is commented out by default.
			// printf("%d\n", *element);
		}

		printf(
			"The page linked list is %zu elements long\n\n",
			TotalElementAmountOfPageLinkedList(&linkedList));
	} DeinitPageLinkedList(&linkedList);

	// NOTE: This is a test suite testing Slice.
	linkedList = InitPageLinkedList(USE_DEFAULT_CAP, sizeof(uint8_t)); {
		for(int i = 0; i < 200000; i++) {

			// NOTE: Since an element can have a maximum capacity of 255 bytes,
			// the Slice's byteAmount is in uint8_t, testing should test
			// elements up to 255 bytes big (In total, including the byte
			// amount for the slice itself.
			size_t byteAmount = (i % (MAX_SLICE_BUFFER_BYTE_AMOUNT - 1)) + 1;
			Slice *element = AddSliceToPageLinkedList(
				&linkedList, byteAmount);

			for(int writeIndex = 0; writeIndex < byteAmount; writeIndex++) {
				element->buffer[writeIndex] = writeIndex;
			}
		}

		PageLinkedListIter iter = InitPageLinkedListIter(&linkedList);
		while(NextSliceInLinkedListIter(&iter, 1)) {
			Slice *element = (Slice *)(iter.element);

			// NOTE: This is commented out because printing all these out takes
			// a fair bit of time, printing is slow (Thanks to Microslop!, see
			// refterm).
			// printf("%d\n", element->buffer[BufferByteAmountInSlice(
			// 	element->byteAmount) - 1]);
		}

		for(int i = 0; /* ... */; i += 1000) {
			Slice *element = NthSliceInPageLinkedList(&linkedList, i);

			if(element == NULL) { break; }

			// NOTE: This print statement won't necessarily slow the program
			// down, but it can clog up the terminal output buffer. As such,
			// it is commented out by default.
			// printf("%d\n", element->buffer[BufferByteAmountInSlice(
			// 	element->byteAmount) - 1]);
		}

		// REMARK: The answer to life!
		SliceRef testRef = SliceIntoRef(NthSliceInPageLinkedList(
			&linkedList, 42));

		printf(
			"Test reference from a custom size element is:\n"
			"%zd bytes long and whose last number is %d\n\n",
			testRef.byteAmount,
			testRef.buffer[

				// NOTE: Since Slice.byteAmount encompasses the whole of the
				// slice, including struct properties brought in by Slice,
				// need to be accounted for.
				testRef.byteAmount - 1 - sizeof(Slice)]);
	} DeinitPageLinkedList(&linkedList);

	{

		// NOTE: This only works for string constants, since they are in a
		// constant pool of some sort (Likely .bss).
		SliceRef testRef = SliceRefFromCString("Hello, World!");
		printf(
			"String \"%*s\" is %zd bytes long\n",

			// REMARK: cl demands an int for whatever reason.
			(int)(StringByteAmountInSlice(testRef.byteAmount)), testRef.buffer,
			testRef.byteAmount);
	}

	// NOTE: This is a test suite using SliceBuilder.
	linkedList = InitPageLinkedList(USE_DEFAULT_CAP, sizeof(uint8_t)); {
		SliceBuilder builder = InitSliceBuilder(&linkedList);
		uint8_t startChar = 'A';
		AddToSliceBuilder(&builder, sizeof(uint8_t), &startChar);
		AddSliceRefToBuilder(&builder, SliceRefFromCString("Hello, "));
		AddSliceRefToBuilder(&builder, SliceRefFromCString("world!"));

		// NOTE: Null terminator, since we are building a string.
		AddConstToSliceBuilder(&builder, sizeof(uint8_t), 0);

		printf(
			"Built a string that is %zd bytes long: \"%s\"\n",
			builder.slice->byteAmount, &builder.slice->buffer[0]);
	} DeinitPageLinkedList(&linkedList);

	printf("\nPress enter to exit this program's console.\n");
	getchar();
	return 0;
}
