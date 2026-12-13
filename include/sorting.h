// sorting.h - own sorting algorithms (Ayesha). Templates: write bodies in THIS file.
#ifndef SORTING_H
#define SORTING_H

// before(a, b) returns true if a should come BEFORE b in the result.
// Example: sort shelters by utilization, highest first.

template <typename T>
void mergeSort(T arr[], int n, bool (*before)(const T&, const T&));      // O(n log n)

template <typename T>
void insertionSort(T arr[], int n, bool (*before)(const T&, const T&));  // O(n^2)

// TODO (Ayesha): bodies below (mergeSort needs a helper merge + temp array).

#endif
