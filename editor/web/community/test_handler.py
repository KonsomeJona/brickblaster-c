"""Binary-format and HTTP/storage contract checks; no AWS account is used."""
import base64
import copy
import hashlib
import json
from decimal import Decimal
from pathlib import Path
import types
import unittest
from unittest.mock import patch

import handler


def payload(data=None, **kwargs):
    if data is None:
        data = bytes([0x21, 0x24, 0x08, 0x11, 0x18]) + bytes(385)
    return dict(author='Testeur', title='Mon niveau', filename='level.lvl', world=0,
                difficulty=1, data=base64.b64encode(data).decode(), **kwargs)


class FakeStore:
    def __init__(self):
        self.items = {}
        self.transactions = []
        self.fail = False

    def get_item(self, Key, **kwargs):
        item = self.items.get((Key['pk'], Key['sk']))
        return {'Item': copy.deepcopy(item)} if item else {}

    def query(self, **kwargs):
        rows = sorted((v for (pk, sk), v in self.items.items() if pk == 'PUBLIC'), key=lambda v: v['sk'], reverse=True)
        cursor = kwargs.get('ExclusiveStartKey', {}).get('sk')
        if cursor:
            rows = [v for v in rows if v['sk'] < cursor]
        limit = kwargs['Limit']
        result = {'Items': copy.deepcopy(rows[:limit])}
        if len(rows) > limit:
            result['LastEvaluatedKey'] = {'pk': 'PUBLIC', 'sk': rows[limit-1]['sk']}
        return result

    def transact_write_items(self, TransactItems):
        self.transactions.append(TransactItems)
        if self.fail:
            raise RuntimeError('storage detail must not escape')
        staged = {}
        for transaction in TransactItems:
            request = transaction['Put']
            assert request['ConditionExpression'] == 'attribute_not_exists(pk)'
            item = {k: Decimal(v['N']) if 'N' in v else v['S'] for k, v in request['Item'].items()}
            key = (item['pk'], item['sk'])
            assert key not in self.items
            staged[key] = item
        self.items.update(staged)


class Serializer:
    def serialize(self, value):
        return {'N': str(value)} if isinstance(value, int) else {'S': value}


class FormatTests(unittest.TestCase):
    def test_original_banks_and_every_level_preserve_bytes(self):
        assets = Path(__file__).resolve().parents[2] / 'assets/levels'
        for world, name in enumerate(('Blaster.lv0', 'Blaster.lv1', 'blaster.lv2')):
            data = (assets / name).read_bytes()
            request = payload(data); request.update(world=world, filename=name)
            meta, decoded = handler.validate(request)
            self.assertEqual(decoded, data)
            self.assertEqual(meta['levels'], 40)
            self.assertEqual(meta['sha256'], hashlib.sha256(data).hexdigest())
            for level in range(40):
                block = data[level*390:(level+1)*390]
                self.assertEqual(handler.validate(payload(block))[1], block)

    def test_all_brush_codes_and_full_bank_without_sentinel(self):
        codes = bytes(base | color << 6 for base in (0x21, 0x24, 0x08, 0x11, 0x18) for color in range(4))
        level = codes + bytes(390-len(codes))
        meta, data = handler.validate(payload(level*80))
        self.assertEqual(meta['levels'], 80)
        self.assertEqual(data, level*80)

    def test_bad_sizes_and_active_codes_rejected(self):
        for data in (b'', bytes(389), bytes(391), bytes(31201), bytes([255])*390,
                     bytes([0x01])+bytes(389), bytes([0x21, 255])+bytes(388)):
            with self.subTest(size=len(data)), self.assertRaises(ValueError):
                handler.validate(payload(data))
        request = payload(); request['data'] = '!not-base64!'
        with self.assertRaises(ValueError): handler.validate(request)

    def test_unused_bank_bytes_are_preserved(self):
        data = bytes(390) + b'\xff' + bytes(range(256))*120 + bytes(89)
        self.assertEqual(len(data), 31200)
        meta, decoded = handler.validate(payload(data))
        self.assertEqual(meta['levels'], 1)
        self.assertEqual(decoded, data)

    def test_metadata_and_filename(self):
        for field, value in [('author', ''), ('title', 'a'*101), ('author', 'x\ny'),
                             ('world', 3), ('world', True), ('difficulty', '1')]:
            request = payload(); request[field] = value
            with self.subTest(field=field), self.assertRaises(ValueError): handler.validate(request)
        request = payload(); request['filename'] = '../x\r\nheader.lv1'; request['title'] = '<img src=x onerror=alert(1)>'
        meta, _ = handler.validate(request)
        self.assertEqual(meta['filename'], 'x__header.lvl')
        self.assertEqual(meta['title'], request['title'])


class RouteTests(unittest.TestCase):
    def setUp(self):
        self.store = FakeStore()
        boto = types.ModuleType('boto3')
        boto.resource = lambda name: types.SimpleNamespace(Table=lambda name: self.store)
        boto.client = lambda name: self.store
        serializer = types.ModuleType('boto3.dynamodb.types'); serializer.TypeSerializer = Serializer
        self.modules = patch.dict('sys.modules', {'boto3': boto, 'boto3.dynamodb.types': serializer})
        self.modules.start()
        self.environment = patch.dict('os.environ', {'TABLE_NAME': 'test-table'})
        self.environment.start()

    def tearDown(self):
        self.environment.stop(); self.modules.stop()

    def request(self, method, path, data=None, **kwargs):
        event = {'requestContext': {'http': {'method': method}}, 'rawPath': path, **kwargs}
        if data is not None: event['body'] = json.dumps(data)
        return handler.handler(event, None)

    def publish(self, data=None):
        result = self.request('POST', '/levels', payload(data))
        self.assertEqual(result['statusCode'], 201, result)
        return json.loads(result['body'])

    def test_publish_list_metadata_download_exact(self):
        level = bytes([0xe4, 0xd8]) + bytes(388)
        meta = self.publish(level)
        self.assertEqual(len(self.store.transactions), 1)
        self.assertEqual(len(self.store.transactions[0]), 2)
        listing = json.loads(self.request('GET', '/levels')['body'])
        self.assertEqual(listing['levels'], [meta])
        info = self.request('GET', '/levels/'+meta['id']+'/metadata')
        self.assertEqual(json.loads(info['body']), meta)
        result = self.request('GET', '/levels/'+meta['id'])
        self.assertEqual(base64.b64decode(result['body']), level)
        self.assertTrue(result['isBase64Encoded'])
        self.assertEqual(result['headers']['content-type'], 'application/octet-stream')

    def test_pagination(self):
        identifiers = {self.publish()['id'] for _ in range(35)}
        first = json.loads(self.request('GET', '/levels')['body'])
        self.assertEqual(len(first['levels']), 30)
        second = json.loads(self.request('GET', '/levels', queryStringParameters={'cursor': first['cursor']})['body'])
        self.assertEqual(len(second['levels']), 5)
        self.assertEqual({row['id'] for row in first['levels']+second['levels']}, identifiers)
        self.assertIsNone(second['cursor'])

    def test_failures_and_missing_routes(self):
        self.store.fail = True
        result = self.request('POST', '/levels', payload())
        self.assertEqual(result['statusCode'], 503)
        self.assertNotIn('storage detail', result['body'])
        self.assertEqual(self.store.items, {})
        for path in ('/levels/nope', '/levels/nope/metadata', '/unknown'):
            self.assertEqual(self.request('GET', path)['statusCode'], 404)
        self.assertEqual(self.request('GET', '/levels', queryStringParameters={'cursor':'wrong'})['statusCode'], 400)
        self.assertEqual(self.request('POST', '/levels', body='x'*70001)['statusCode'], 413)
        self.assertEqual(self.request('POST', '/levels', body='invalid json')['statusCode'], 400)

    def test_base64_encoded_request(self):
        body = base64.b64encode(json.dumps(payload()).encode()).decode()
        self.assertEqual(self.request('POST', '/levels', body=body, isBase64Encoded=True)['statusCode'], 201)


if __name__ == '__main__':
    unittest.main()
