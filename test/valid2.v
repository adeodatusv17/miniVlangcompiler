module main

struct Box {
    width int
    height int
}

fn (box Box) area() int {
    return box.width * box.height
}

fn main() int {
    mut boxes := [Box{width: 2, height: 3}, Box{width: 4, height: 5}]

    for mut i := 0; i < len(boxes); i = i + 1 {
        println(boxes[i].area())
    }

    if (boxes[0].area() < boxes[1].area()) {
        return boxes[1].area()
    } else {
        return boxes[0].area()
    }
}
