void bubbleSort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

int isSorted(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        if (arr[i] > arr[i + 1]) {
            return 0;
        }
    }
    return 1;
}

int main() {
    int arr[5];
    int size = 5;

    arr[0] = 4;
    arr[1] = 2;
    arr[2] = 7;
    arr[3] = 1;
    arr[4] = 3;

    putarray(size, arr);

    // Sort the array using bubble sort
    bubbleSort(arr, size);

    putarray(size, arr);

    // Check if the array is sorted
    int sortedStatus = isSorted(arr, size);
    if (sortedStatus) {
        return 200;
    } else {
        return 0;
    }
}