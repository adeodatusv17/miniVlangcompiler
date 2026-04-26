module main

struct Box {
    width int
    height int
}

fn area(box Box) int {
    return box.width * box.height
}

fn first(values []int) int {
    return values[0]
}

fn main() int {
    mut data []int = [5, 6, 7]
    mut i := 0

    for i < len(data) {
        data[i] = data[i] + 1
        i = i + 1
    }

    return first(data)
}
