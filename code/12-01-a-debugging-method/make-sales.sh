awk 'BEGIN {
    n = split("bread;250|milk;120|butter;239|tea;399|honey;520|" \
              "apples;180|cheese;310|olive oil, large bottle;899|" \
              "coffee;649|rye bread from the bakery;420", article, "|")
    for (i = 1; i <= 400; i++)
        print (i == 287 ? "cheese with herbs and garlic;365" : article[i % n + 1])
}' > sales.txt
