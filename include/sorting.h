// sorting.h - our own sorting algorithms (Ayesha). Templates, so all the code is in this header.
// before(a, b) must return true if a should come BEFORE b in the result.
// Both sorts are stable: equal items keep their original order.
// Used for: shelter utilization report (merge sort), high-risk zones (insertion sort),
// bottlenecks (merge sort) and the performance comparison.
#ifndef SORTING_H
#define SORTING_H

// ---------- Merge sort: O(n log n) time, O(n) extra memory ----------

// Merge the two sorted halves arr[lo..mid] and arr[mid+1..hi] using temp.
template <typename T>
void mergeHalves(T arr[], T temp[], int lo, int mid, int hi, bool (*before)(const T&, const T&)) {
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        if (before(arr[j], arr[i])) temp[k++] = arr[j++];   // right item only if strictly before (stable)
        else                        temp[k++] = arr[i++];
    }
    while (i <= mid) temp[k++] = arr[i++];                 // copy what is left of the left half
    while (j <= hi)  temp[k++] = arr[j++];                 // copy what is left of the right half
    for (k = lo; k <= hi; k++) arr[k] = temp[k];
}

// Sort arr[lo..hi]: sort both halves, then merge them.
template <typename T>
void mergeSortRange(T arr[], T temp[], int lo, int hi, bool (*before)(const T&, const T&)) {
    if (lo >= hi) return;                                  // 0 or 1 item: already sorted
    int mid = lo + (hi - lo) / 2;
    mergeSortRange(arr, temp, lo, mid, before);
    mergeSortRange(arr, temp, mid + 1, hi, before);
    mergeHalves(arr, temp, lo, mid, hi, before);
}

template <typename T>
void mergeSort(T arr[], int n, bool (*before)(const T&, const T&)) {
    if (n < 2) return;
    T* temp = new T[n];
    mergeSortRange(arr, temp, 0, n - 1, before);
    delete[] temp;
}

// ---------- Insertion sort: O(n^2) time (O(n) if already sorted), no extra memory ----------
template <typename T>
void insertionSort(T arr[], int n, bool (*before)(const T&, const T&)) {
    for (int i = 1; i < n; i++) {
        T key = arr[i];
        int j = i - 1;
        while (j >= 0 && before(key, arr[j])) {            // shift bigger items one place right
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

#endif
