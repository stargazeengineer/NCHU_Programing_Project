import unittest
from locations import GEO, LANDMARKS, nearest_spot, parse_coordinates, distance_km
from map_view import route_map

class LocationTests(unittest.TestCase):
    def setUp(self):
        self.spots={i:{'x':0,'y':0} for i in [*GEO,83,99,116,120]}
        self.spots[0]={'x':9,'y':11}
        self.spots[88]={'x':10,'y':11}
        self.spots[22]={'x':5,'y':11}

    def test_reference_match(self):
        for i,point in GEO.items():
            self.assertEqual(nearest_spot(point,self.spots),(i,0.0))
        self.assertEqual(nearest_spot(LANDMARKS[next(iter(LANDMARKS))],self.spots)[0],22)
        self.assertEqual(nearest_spot(parse_coordinates('24.137, 120.687'),self.spots)[0],88)

    def test_validation(self):
        for s in ['','120.687,24.137','nan,120.7','24,121,5','abc,def','0,0']:
            with self.assertRaises(ValueError): parse_coordinates(s)
        self.assertEqual(parse_coordinates('24.137，120.687'),(24.137,120.687))
        self.assertGreater(distance_km(GEO[0],GEO[88]),0)

    def test_map(self):
        plan={'steps':[{'id':0,'day':1,'start':600,'end':660},{'id':83,'day':1,'start':960,'end':1080},{'id':88,'day':1,'start':1100,'end':1145}]}
        cfg={'ids':[0,83,88,22],'days':2,'x':9,'y':11,'start_id':0,'requested_point':(24.137,120.683),'start_request':'test'}
        fig,missing,has_start=route_map(plan,cfg,self.spots,str,['#087F8C','#D97742'],str)
        self.assertEqual(missing,[83]); self.assertTrue(has_start)
        self.assertEqual(fig.layout.map.style,'open-street-map')
        self.assertEqual([t.name for t in fig.data if t.name],['未安排','Day 1','模型起點','原始出發地'])
        self.assertEqual(list(fig.data[1].text),['1. 0','3. 88'])
        self.assertTrue(all(t.mode=='markers' for t in fig.data))
        self.assertTrue(fig.to_json())
        fig,missing,has_start=route_map({'steps':[]},{'ids':[83],'days':1,'x':30,'y':30,'start_id':None},self.spots,str,['#087F8C'],str)
        self.assertFalse(has_start); self.assertEqual(missing,[83]); self.assertTrue(fig.to_json())

if __name__=='__main__': unittest.main()
