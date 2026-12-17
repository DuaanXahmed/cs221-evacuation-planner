// sorting.h - our own sorting algorithms (Ayesha). Templates, so all the code is in this header.
//
// HOW TO USE:
//   You pass a function before(a, b). It must return true if a should come BEFORE b in the result.
//   Example: before = "a.used > b.used" sorts the fullest shelter first.
//   "bool (*before)(const T&, const T&)" is a FUNCTION POINTER: a variable that holds a function.
//
// Both sorts are stable: equal items keep their original order.
// Used for: shelter utilization report (merge sort), high-risk zones (insertion sort),
// bottlenecks (merge sort) and the performance comparison.
#ifndef SORTING_H
#define SORTING_H

// ---------- Merge sort: O(n log n) time, O(n) extra memory ----------
// Idea: split the array in two halves, sort each half (by calling itself = recursion),
// then MERGE the two sorted halves into one sorted part.
// Example: [5 2 | 4 1] -> [2 5] and [1 4] -> merge -> [1 2 4 5]

// Merge the two sorted halves arr[lo..mid] and arr[mid+1..hi] using temp.
template <typename T>
void mergeHalves(T arr[], T temp[], int lo, int mid, int hi, bool (*before)(const T&, const T&)) {
    int i = lo, j = mid + 1, k = lo;     // i walks the left half, j the right half, k writes into temp
    while (i <= mid && j <= hi) {         // take the smaller front item each time
        if (before(arr[j], arr[i])) temp[k++] = arr[j++];   // right item only if strictly before (stable)
        else                        temp[k++] = arr[i++];
    }
    while (i <= mid) temp[k++] = arr[i++];                 // copy what is left of the left half
    while (j <= hi)  temp[k++] = arr[j++];                 // copy what is left of the right half
    for (k = lo; k <= hi; k++) arr[k] = temp[k];           // copy the merged part back into arr
}

// Sort arr[lo..hi]: sort both halves, then merge them.
template <typename T>
void mergeSortRange(T arr[], T temp[], int lo, int hi, bool (*before)(const T&, const T&)) {
    if (lo >= hi) return;                                  // 0 or 1 item: already sorted
    int mid = lo + (hi - lo) / 2;                          // middle (written this way so it cannot overflow)
    mergeSortRange(arr, temp, lo, mid, before);
    mergeSortRange(arr, temp, mid + 1, hi, before);
    mergeHalves(arr, temp, lo, mid, hi, before);
}

// Sort the first n items of arr.
template <typename T>
void mergeSort(T arr[], int n, bool (*before)(const T&, const T&)) {
    if (n < 2) return;
    T* temp = new T[n];                                    // the O(n) extra memory
    mergeSortRange(arr, temp, 0, n - 1, before);
    delete[] temp;
}

// ---------- Insertion sort: O(n^2) time (O(n) if already sorted), no extra memory ----------
// Idea: like sorting playing cards in your hand. Take the next card (key) and slide it left
// until the card before it should come first.
// Example: [2 5 | 4] -> key 4: 5 moves right -> [2 4 5]
template <typename T>
void insertionSort(T arr[], int n, bool (*before)(const T&, const T&)) {
    for (int i = 1; i < n; i++) {                          // arr[0..i-1] is already sorted
        T key = arr[i];
        int j = i - 1;
        while (j >= 0 && before(key, arr[j])) {            // shift bigger items one place right
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;                                  // put key into the gap
    }
}

#endif
