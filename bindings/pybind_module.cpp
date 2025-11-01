#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "lob/order_book.hpp"
#include "lob/side.hpp"

namespace py = pybind11;
using namespace lob;

PYBIND11_MODULE(lob_core, m) {
    m.doc() = "Limit Order Book C++ core";
    
    py::enum_<Side>(m, "Side")
        .value("Buy", Side::Buy)
        .value("Sell", Side::Sell);
    
    py::class_<OrderBook>(m, "OrderBook")
        .def(py::init<>())
        .def("submit_limit", [](OrderBook& book, Side side, Price price, Quantity qty) {
            auto [trades, resting_id] = book.submit_limit(side, price, qty);
            return resting_id.value_or(0);  // return ID or 0
        }, py::arg("side"), py::arg("price"), py::arg("qty"))
        .def("submit_market", [](OrderBook& book, Side side, Quantity qty) {
            auto [trades, resting_id] = book.submit_market(side, qty);
            return resting_id.value_or(0);
        }, py::arg("side"), py::arg("qty"))
        .def("cancel", &OrderBook::cancel, py::arg("order_id"))
        .def("best_bid", [](const OrderBook& book) {
            auto bid = book.best_bid();
            return bid.has_value() ? py::cast(*bid) : py::cast(nullptr);
        })
        .def("best_ask", [](const OrderBook& book) {
            auto ask = book.best_ask();
            return ask.has_value() ? py::cast(*ask) : py::cast(nullptr);
        })
        .def("depth_at", &OrderBook::depth_at, py::arg("side"), py::arg("price"))
        .def("total_resting_qty", &OrderBook::total_resting_qty, py::arg("side"));
}

