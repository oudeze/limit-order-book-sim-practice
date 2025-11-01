#!/usr/bin/env python3
"""Generate sample event CSV for replay benchmark"""

import csv
import random
import sys

# Fixed seed for deterministic output
random.seed(42)

def generate_events(num_events=10000, output_file='sample_events.csv'):
    events = []
    
    # Base price in ticks (e.g., 10000 = $100.00)
    base_price = 10000
    spread = 50  # 50 ticks spread
    
    # Track orders for cancel
    resting_orders = []  # (client_oid, side, price)
    
    for i in range(num_events):
        ts = i * 1000  # microseconds
        
        # 80% limit, 10% market, 10% cancel
        r = random.random()
        if r < 0.8:
            # Limit order
            side = random.choice(['buy', 'sell'])
            price = base_price + random.randint(-spread, spread)
            qty = random.randint(10, 100)
            client_oid = i
            
            resting_orders.append((client_oid, side, price))
            events.append([ts, 'limit', 'AAPL', side, price, qty, client_oid])
            
        elif r < 0.9:
            # Market order
            side = random.choice(['buy', 'sell'])
            price = 0  # market orders ignore price
            qty = random.randint(10, 50)
            client_oid = i
            
            events.append([ts, 'market', 'AAPL', side, price, qty, client_oid])
            
        else:
            # Cancel order
            if resting_orders:
                idx = random.randint(0, len(resting_orders) - 1)
                client_oid, side, price = resting_orders.pop(idx)
                events.append([ts, 'cancel', 'AAPL', side, price, 0, client_oid])
    
    # Write CSV
    with open(output_file, 'w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['ts', 'event_type', 'symbol', 'side', 'price', 'qty', 'client_oid'])
        writer.writerows(events)
    
    print(f"Generated {len(events)} events to {output_file}")

if __name__ == '__main__':
    num_events = int(sys.argv[1]) if len(sys.argv) > 1 else 10000
    output_file = sys.argv[2] if len(sys.argv) > 2 else '../data/sample_events.csv'
    generate_events(num_events, output_file)

